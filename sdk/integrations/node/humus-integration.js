// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: MIT
//
// Write a Humus integration's program in JavaScript, for Node 18 or later.
//
// Copy this file into your integration's folder, beside integration.json,
// and use it from your main.js:
//
//   const { Integration, File, Failure } = require('./humus-integration');
//
//   const humus = new Integration();
//
//   humus.command('make-tone', async (call) => {
//     call.progress(0, 1, 'tuning');
//     return new File(await writeTheTone(call.input.note, call.folder));
//   });
//
//   humus.run();
//
// Humus starts the program, talks to it one JSON-RPC 2.0 message per line on
// standard input and output (sdk/integrations/README.md has the whole
// conversation), and stops it. This file speaks that conversation, so a
// command is a plain (async) function: it gets a Call and returns its answer.
//
// What a command may return:
//   undefined or a string   text, which Humus shows for a "text" command
//   new File(path)          a file Humus puts in the slot it was chosen on
//   an object               data (structuredContent), such as { options: [...] }
//                           for a setting's options_from
//   new Answer(text, data)  both, said exactly
//
// Throw new Failure('what went wrong') to answer with an error the person
// reads. Commands run side by side, so a long one does not hold up the
// others, a Stop, or the calls Humus makes meanwhile.
'use strict';

const path = require('path');
const os = require('os');
const readline = require('readline');

const PROTOCOL = '1';
const NO_SUCH_METHOD = -32601;
const REFUSED_START = -32000;

class Failure extends Error {}

class Cancelled extends Error {
  constructor() { super('stopped'); }
}

class HumusError extends Error {}

class File {
  constructor(file, extra = {}) {
    this.path = path.resolve(file);
    this.extra = extra;
  }
}

class Answer {
  constructor(text = '', data = undefined, error = false) {
    this.text = text;
    this.data = data;
    this.error = error;
  }
}

class Call {
  constructor(integration, name, args, meta) {
    this._integration = integration;
    this._token = meta.progressToken;
    this._stop = new AbortController();
    this.command = name;
    this.input = args && typeof args === 'object' && !Array.isArray(args) ? args : {};
    this.settings = { ...integration.settings };
    this.target = meta.target || {};
    this.on = this.target.on;
    this.box = this.target.box;
    this.param = this.target.param;
    this.slot = this.target.slot;
    this.folder = this.target.folder || os.tmpdir();
  }

  // Aborts once the person pressed Stop; hand it to fetch() and the like.
  get signal() { return this._stop.signal; }

  get cancelled() { return this._stop.signal.aborted; }

  // Throws Cancelled if the person pressed Stop; call it between steps.
  check() {
    if (this.cancelled) throw new Cancelled();
  }

  // Moves the card's bar: done out of total, with a line of text.
  progress(done, total, message = '') {
    if (this._token === undefined || this._token === null) return;
    const params = { progressToken: this._token, progress: done, message };
    if (total) params.total = total;
    this._integration.notify('notifications/progress', params);
  }

  // Calls a Humus API operation, within the manifest's permissions.
  humus(operation, args = {}) { return this._integration.humus(operation, args); }

  // A line for the developer, shown by `make debug`.
  log(line) { this._integration.log(line); }
}

class Integration {
  constructor({ input = process.stdin, output = process.stdout } = {}) {
    this.settings = {};
    this.about = {};
    this.api = undefined;
    this._input = input;
    this._output = output;
    this._commands = new Map();
    this._onSettings = null;
    this._calls = new Map();
    this._waiting = new Map();
    this._nextId = 1;
    this._open = false;
  }

  // Registers the function that runs the command `name`.
  command(name, run) {
    this._commands.set(name, run);
    return this;
  }

  // Called with the settings at the start and whenever the person changes
  // them; throw a Failure to refuse the start.
  onSettings(react) {
    this._onSettings = react;
    return this;
  }

  // Answers Humus until it closes the conversation.
  run() {
    const lines = readline.createInterface({ input: this._input, crlfDelay: Infinity });
    lines.on('line', (line) => {
      let message;
      try {
        message = JSON.parse(line);
      } catch {
        return;
      }
      if (message && typeof message === 'object' && !Array.isArray(message)) this._receive(message);
    });
    return new Promise((resolve) => lines.on('close', () => {
      this._closed();
      resolve();
    }));
  }

  // Calls a Humus API operation: the data when the answer is JSON,
  // otherwise its text. Rejects with a HumusError.
  humus(operation, args = {}) {
    if (!this._open) return Promise.reject(new HumusError('call Humus after it has started the program'));
    const id = `p${this._nextId++}`;
    return new Promise((resolve, reject) => {
      this._waiting.set(id, { resolve, reject });
      this.send({ id, method: 'tools/call', params: { name: operation, arguments: args } });
    });
  }

  log(line) { this.notify('notifications/message', { level: 'info', data: String(line) }); }

  notify(method, params) { this.send({ method, params }); }

  send(message) { this._output.write(`${JSON.stringify({ jsonrpc: '2.0', ...message })}\n`); }

  _receive(message) {
    const { method, id } = message;
    const params = message.params || {};
    if (method === undefined && id !== undefined) this._answered(id, message);
    else if (method === 'initialize') this._start(id, params);
    else if (method === 'humus/settingsChanged') {
      this.settings = params.settings || this.settings;
      this._react();
    } else if (method === 'tools/call') this._call(id, params);
    else if (method === 'notifications/cancelled') {
      const call = this._calls.get(JSON.stringify(params.requestId));
      if (call) call._stop.abort();
    } else if (method === 'ping') this.send({ id, result: {} });
    else if (id !== undefined && method !== undefined) {
      this.send({ id, error: { code: NO_SUCH_METHOD, message: `no method ${method}` } });
    }
  }

  _start(id, params) {
    this.settings = params.settings || {};
    this.about = params.integration || {};
    this.api = params.api;
    try {
      this._react();
    } catch (refused) {
      if (!(refused instanceof Failure)) throw refused;
      this.send({ id, error: { code: REFUSED_START, message: refused.message } });
      return;
    }
    this._open = true;
    this.send({
      id,
      result: {
        protocolVersion: params.protocolVersion || PROTOCOL,
        serverInfo: { name: this.about.id || 'integration', version: this.about.version || '' },
      },
    });
  }

  _react() {
    if (this._onSettings) this._onSettings({ ...this.settings });
  }

  async _call(id, params) {
    const call = new Call(this, params.name, params.arguments || {}, params._meta || {});
    const key = JSON.stringify(id);
    this._calls.set(key, call);
    let result;
    try {
      const run = this._commands.get(call.command);
      result = run ? resultOf(await run(call)) : resultOf(new Answer(`there is no command ${call.command}`, undefined, true));
    } catch (failed) {
      if (failed instanceof Cancelled || call.cancelled) result = resultOf(new Answer('stopped', undefined, true));
      else if (failed instanceof Failure || failed instanceof HumusError) result = resultOf(new Answer(failed.message, undefined, true));
      else {
        process.stderr.write(`${failed && failed.stack ? failed.stack : failed}\n`);
        result = resultOf(new Answer(`it went wrong inside the integration: ${failed && failed.message}`, undefined, true));
      }
    } finally {
      this._calls.delete(key);
    }
    this.send({ id, result });
  }

  _answered(id, message) {
    const waiter = this._waiting.get(id);
    if (!waiter) return;
    this._waiting.delete(id);
    if (message.error) {
      waiter.reject(new HumusError(message.error.message || 'Humus refused the call'));
      return;
    }
    const result = message.result || {};
    const text = (result.content || []).filter((c) => c.type === 'text').map((c) => c.text).join('\n');
    if (result.isError || text.startsWith('error')) waiter.reject(new HumusError(text));
    else waiter.resolve(readAnswer(text));
  }

  _closed() {
    for (const waiter of this._waiting.values()) waiter.reject(new HumusError('Humus closed the conversation'));
    this._waiting.clear();
    for (const call of this._calls.values()) call._stop.abort();
  }
}

function readAnswer(text) {
  try {
    const value = JSON.parse(text);
    return value && typeof value === 'object' ? value : text;
  } catch {
    return text;
  }
}

function resultOf(value) {
  if (value instanceof Answer) {
    const out = { content: [{ type: 'text', text: value.text }], isError: Boolean(value.error) };
    if (value.data !== undefined) out.structuredContent = value.data;
    return out;
  }
  if (value instanceof File) return resultOf(new Answer(value.path, { ...value.extra, file: value.path }));
  if (value && typeof value === 'object') return resultOf(new Answer(JSON.stringify(value), value));
  return resultOf(new Answer(value === undefined || value === null ? 'done' : String(value)));
}

module.exports = { Integration, Call, File, Answer, Failure, Cancelled, HumusError, PROTOCOL };
