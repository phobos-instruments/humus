# SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
# SPDX-License-Identifier: MIT
"""Write a Humus integration's program in Python.

Copy this file into your integration's folder, beside integration.json, and
use it from your main.py:

    from humus_integration import Integration, File, Failure

    humus = Integration()

    @humus.command("make-tone")
    def make_tone(call):
        call.progress(0, 1, "tuning")
        path = write_the_tone(call.input["note"], call.folder)
        return File(path)

    humus.run()

Humus starts the program, talks to it one JSON-RPC 2.0 message per line on
standard input and output (sdk/integrations/README.md has the whole
conversation), and stops it. This file speaks that conversation, so a command
is a plain function: it gets a Call and returns its answer.

What a command may return:
    None or a string      text, which Humus shows for a "text" command
    File(path)            a file Humus puts in the slot it was chosen on
    a dict                data (structuredContent), such as {"options": [...]}
                          for a setting's options_from
    Answer(text, data)    both, said exactly

Raise Failure("what went wrong") to answer with an error the person reads.

Each command runs on a thread of its own, so a long one does not hold up the
others, a Stop, or the calls Humus makes meanwhile. It needs Python 3.8 or
later and nothing beyond the standard library.
"""
import itertools
import json
import os
import sys
import tempfile
import threading
import traceback

__all__ = ["Integration", "Call", "File", "Answer", "Failure", "Cancelled", "HumusError"]

PROTOCOL = "1"
NO_SUCH_METHOD = -32601
REFUSED_START = -32000


class Failure(Exception):
    """Raise it from a command: the person reads its message."""


class Cancelled(Exception):
    """Raised by Call.check() once the person pressed Stop."""


class HumusError(Exception):
    """Humus refused a call made with Call.humus(); the message says why."""


class File:
    """A command's answer that is a file; extra keys travel with it as data."""

    def __init__(self, path, **extra):
        self.path = os.path.abspath(path)
        self.extra = extra


class Answer:
    """A command's answer said exactly: text, data, and whether it failed."""

    def __init__(self, text="", data=None, error=False):
        self.text = text
        self.data = data
        self.error = error


class Call:
    """One run of a command: its input, where it was chosen, and the way
    back to Humus while it works."""

    def __init__(self, integration, name, arguments, meta):
        self._integration = integration
        self._token = meta.get("progressToken")
        self._stop = threading.Event()
        self.command = name
        self.input = arguments if isinstance(arguments, dict) else {}
        self.settings = dict(integration.settings)
        self.target = meta.get("target") or {}
        self.on = self.target.get("on")
        self.box = self.target.get("box")
        self.param = self.target.get("param")
        self.slot = self.target.get("slot")
        self.folder = self.target.get("folder") or tempfile.gettempdir()

    @property
    def cancelled(self):
        """True once the person pressed Stop."""
        return self._stop.is_set()

    def check(self):
        """Raise Cancelled if the person pressed Stop; call it between steps."""
        if self._stop.is_set():
            raise Cancelled()

    def progress(self, done, total=None, message=""):
        """Move the card's bar: done out of total, with a line of text."""
        if self._token is None:
            return
        params = {"progressToken": self._token, "progress": done, "message": message}
        if total:
            params["total"] = total
        self._integration.notify("notifications/progress", params)

    def humus(self, operation, **arguments):
        """Call a Humus API operation, within the manifest's permissions."""
        return self._integration.humus(operation, **arguments)

    def log(self, line):
        """A line for the developer, shown by `make debug`."""
        self._integration.log(line)


class Integration:
    def __init__(self, source=None, sink=None):
        self.settings = {}
        self.about = {}
        self.api = None
        self._source = source or sys.stdin.buffer
        self._sink = sink or sys.stdout.buffer
        self._commands = {}
        self._on_settings = None
        self._write = threading.Lock()
        self._state = threading.Lock()
        self._calls = {}
        self._waiting = {}
        self._ids = itertools.count(1)
        self._open = False

    def command(self, name):
        """Decorate the function that runs the command `name`."""
        def register(run):
            self._commands[name] = run
            return run
        return register

    def on_settings(self, react):
        """Decorate a function called with the settings at the start and
        whenever the person changes them; raise Failure to refuse the start."""
        self._on_settings = react
        return react

    def run(self):
        """Answer Humus until it closes the conversation."""
        try:
            for message in self._messages():
                self._receive(message)
        finally:
            self._closed()

    def humus(self, operation, **arguments):
        """Call a Humus API operation and wait for its answer: the data when
        the answer is JSON, otherwise its text. Raises HumusError."""
        if not self._open:
            raise HumusError("call Humus after it has started the program")
        ident = "p%d" % next(self._ids)
        waiter = {"done": threading.Event()}
        with self._state:
            self._waiting[ident] = waiter
        self.send({"id": ident, "method": "tools/call", "params": {"name": operation, "arguments": arguments}})
        waiter["done"].wait()
        if "error" in waiter:
            raise HumusError(waiter["error"])
        return waiter["value"]

    def log(self, line):
        self.notify("notifications/message", {"level": "info", "data": str(line)})

    def notify(self, method, params):
        self.send({"method": method, "params": params})

    def send(self, message):
        message["jsonrpc"] = "2.0"
        line = json.dumps(message, ensure_ascii=False, separators=(",", ":")) + "\n"
        with self._write:
            self._sink.write(line.encode("utf-8"))
            self._sink.flush()

    def _messages(self):
        while True:
            raw = self._source.readline()
            if not raw:
                return
            try:
                message = json.loads(raw.decode("utf-8", "replace"))
            except ValueError:
                continue
            if isinstance(message, dict):
                yield message

    def _receive(self, message):
        method = message.get("method")
        params = message.get("params") or {}
        ident = message.get("id")
        if method is None and ident is not None:
            self._answered(ident, message)
        elif method == "initialize":
            self._start(ident, params)
        elif method == "humus/settingsChanged":
            self.settings = params.get("settings") or self.settings
            self._react()
        elif method == "tools/call":
            self._call(ident, params)
        elif method == "notifications/cancelled":
            with self._state:
                call = self._calls.get(repr(params.get("requestId")))
            if call is not None:
                call._stop.set()
        elif method == "ping":
            self.send({"id": ident, "result": {}})
        elif ident is not None and method is not None:
            self.send({"id": ident, "error": {"code": NO_SUCH_METHOD, "message": "no method " + method}})

    def _start(self, ident, params):
        self.settings = params.get("settings") or {}
        self.about = params.get("integration") or {}
        self.api = params.get("api")
        try:
            self._react()
        except Failure as refused:
            self.send({"id": ident, "error": {"code": REFUSED_START, "message": str(refused)}})
            return
        self._open = True
        self.send({"id": ident, "result": {
            "protocolVersion": params.get("protocolVersion", PROTOCOL),
            "serverInfo": {"name": self.about.get("id", "integration"), "version": self.about.get("version", "")}}})

    def _react(self):
        if self._on_settings is not None:
            self._on_settings(dict(self.settings))

    def _call(self, ident, params):
        call = Call(self, params.get("name"), params.get("arguments") or {}, params.get("_meta") or {})
        with self._state:
            self._calls[repr(ident)] = call
        threading.Thread(target=self._work, args=(ident, call), daemon=True).start()

    def _work(self, ident, call):
        try:
            run = self._commands.get(call.command)
            if run is None:
                result = _result(Answer("there is no command " + str(call.command), error=True))
            else:
                result = _result(run(call))
        except Cancelled:
            result = _result(Answer("stopped", error=True))
        except (Failure, HumusError) as said:
            result = _result(Answer(str(said), error=True))
        except Exception as unexpected:
            traceback.print_exc(file=sys.stderr)
            result = _result(Answer("it went wrong inside the integration: %s" % unexpected, error=True))
        finally:
            with self._state:
                self._calls.pop(repr(ident), None)
        self.send({"id": ident, "result": result})

    def _answered(self, ident, message):
        with self._state:
            waiter = self._waiting.pop(ident, None)
        if waiter is None:
            return
        if "error" in message:
            waiter["error"] = (message.get("error") or {}).get("message", "Humus refused the call")
        else:
            result = message.get("result") or {}
            text = "\n".join(c.get("text", "") for c in result.get("content") or [] if c.get("type") == "text")
            if result.get("isError") or text.startswith("error"):
                waiter["error"] = text
            else:
                waiter["value"] = _read(text)
        waiter["done"].set()

    def _closed(self):
        with self._state:
            waiting, self._waiting = self._waiting, {}
            calls = list(self._calls.values())
        for waiter in waiting.values():
            waiter["error"] = "Humus closed the conversation"
            waiter["done"].set()
        for call in calls:
            call._stop.set()


def _read(text):
    try:
        value = json.loads(text)
    except ValueError:
        return text
    return value if isinstance(value, (dict, list)) else text


def _result(value):
    if isinstance(value, Answer):
        out = {"content": [{"type": "text", "text": value.text}], "isError": bool(value.error)}
        if value.data is not None:
            out["structuredContent"] = value.data
        return out
    if isinstance(value, File):
        return _result(Answer(value.path, dict(value.extra, file=value.path)))
    if isinstance(value, dict):
        return _result(Answer(json.dumps(value, ensure_ascii=False), value))
    return _result(Answer("done" if value is None else str(value)))
