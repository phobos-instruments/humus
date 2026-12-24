# Writing an integration

An integration adds commands to Humus's menus, with a program of its own
behind them: make a picture or a sound for a slot, look something up about a
box, change the song. Humus starts the program when one of its commands is
first chosen, talks to it while it works, and stops it when it sits unused.
The program can be written in any language that reads and writes lines of
JSON; this folder has a small library for two of them.

| Folder | What |
|---|---|
| `python/humus_integration.py` | The library for Python 3.8 or later, standard library only |
| `node/humus-integration.js` | The library for JavaScript, Node.js 18 or later, no packages |
| `../../integrations/sample/` | A commented sample integration in Python: start here |
| `../../integrations/sample-node/` | The same sample in JavaScript |

Each library is one file under the MIT licence: copy it into your
integration's folder, beside `integration.json`, and your program needs nothing
else. The samples carry their copies, and a test keeps them identical to these.

The in-app guide's Integrations page has the whole `integration.json`: its
commands, the menus they appear in, the settings window, permissions and
translations. This page is about the program.

## A command is a function

```python
from humus_integration import Integration, File, Failure

humus = Integration()

@humus.command("make-tone")
def make_tone(call):
    call.progress(0, 1, "tuning")
    return File(write_the_tone(call.input["note"], call.folder))

humus.run()
```

```js
const { Integration, File, Failure } = require('./humus-integration');

const humus = new Integration();

humus.command('make-tone', async (call) => {
  call.progress(0, 1, 'tuning');
  return new File(await writeTheTone(call.input.note, call.folder));
});

humus.run();
```

A command gets a `call`:

| | Python | JavaScript |
|---|---|---|
| Its input, defaults filled in | `call.input` | `call.input` |
| The settings when it started | `call.settings` | `call.settings` |
| Where it was chosen | `call.on`, `call.box`, `call.param`, `call.slot` | the same |
| Where a file answer goes | `call.folder` | `call.folder` |
| Move the card's bar | `call.progress(done, total, message)` | the same |
| Has the person pressed Stop? | `call.cancelled`, `call.check()` raises | `call.cancelled`, `call.check()` throws, `call.signal` |
| Call a Humus API operation | `call.humus("describe", name=call.box)` | `await call.humus('describe', { name: call.box })` |
| A line for the debug log (`HUMUS_INTEGRATION_DEBUG`) | `call.log(line)` | the same |

It answers with what it returns: text (a string, or nothing), a file
(`File(path)`), data (a dict or an object, such as `{"options": [...]}` for a
setting's `options_from`), or `Answer(text, data, error)` to say all three.
Raising `Failure("...")` answers with an error the person reads. Any other
exception answers "it went wrong inside the integration" and prints its trace
to standard error, whose last line Humus keeps.

Commands run side by side, each on a thread of its own in Python and as its
own promise in JavaScript, so a long one holds up neither the others nor a
Stop. `on_settings` (Python) or `onSettings` (JavaScript) is called with the
settings at the start and each time the person changes them; raising a Failure
there refuses the start, and the person reads why.

`call.humus()` reaches the operations of the Humus API
(`sdk/api/humus-api.json`), within the permissions `integration.json` asks for.
Each call that changes the patch is one Undo step. An answer that is JSON comes
back as data, anything else as text, and a refusal raises `HumusError`.

## Try it without the app

From a source build, `hum` checks a folder and runs its commands headless:

```
engine/build/hum integration check integrations/sample
engine/build/hum integration run integrations/sample
engine/build/hum integration run integrations/sample make-tone --input '{"note": "C4"}'
engine/build/hum integration run integrations/sample describe-box --box Halogen
engine/build/hum integration run integrations/sample fit-tempo --input '{"bars": 8, "seconds": 15}'
```

`check` reads the manifest, the files its runtime names and its translations,
and says what is wrong; when nothing is, it prints the folder's fingerprint,
the one the person sees when they install its zip. `run` with no command lists
them. With one, it installs
the folder into a throwaway Humus with an empty patch, fills in the command's
input as the popup would (defaults, ranges, required fields), and runs it the
way a menu does. It prints every progress line, every call the program makes
into Humus with its answer, the result, and the patch afterwards:

```
sample 1.0.0: fit-tempo {"bars":8,"seconds":15} on {"on":"canvas"}
  humus <- song {}
  humus -> {"tempo":120,"meter":"4/4",...}
  humus <- set_tempo {"bpm":128.0}
  humus -> tempo set
answered: 8 bars of 4/4 now last 15 seconds, at 128 BPM
patch: tempo 128, 1 box (SoundOut), 1 undo step from the integration
```

| Option | Means |
|---|---|
| `--input JSON` | The command's input; what it leaves out takes its default |
| `--set key=value` | A setting, repeated for each; a `program` setting is otherwise looked for on this computer |
| `--box Class` | The box a box command runs on: a class adds one, a name picks one in `--patch` |
| `--patch file.hum` | Start from this patch instead of an empty one |
| `--seconds N` | Stop the command after N seconds (600 unless you say otherwise) |

It exits 0 when the command answered, 1 when it failed. Nothing it does reaches
your own Humus: settings, secrets and files live in a folder of their own under
the system's temporary folder, which it names at the end.

## Ship it

Give it a `README.md` beside `integration.json`, written for the person who
installs it: where to get the program it runs, how to set it up in Humus, how
to use it and what to do when it fails. Humus shows it from **Read me**, both
before installing and after; `translations/<code>/README.md` is a translation
of the whole page. The samples' Read mes show the shape.

Zip the folder, or its contents, and the person installs the `.zip` from
**Settings ▸ Integrations**. Before anything lands Humus shows them who made
it (`"author"` in `integration.json`), what it runs, the permissions it asks
for and its fingerprint, and the files themselves if they want to read them.
Three rules keep an integration installable and switched on:

- **Ship only what a person can read.** A compiled program or library,
  Python bytecode, WebAssembly, an archive or a link anywhere in the folder
  refuses the install, naming the file. `check` names it first.
- **Never write into your own folder.** Humus remembers the fingerprint the
  person accepted, and an integration whose files change is switched off
  until they accept it again. Write the file a command makes to the call's
  `folder`, and anything of your own, such as a cache, outside the
  integration. Humus starts your program with `PYTHONDONTWRITEBYTECODE` set,
  so Python writes no `__pycache__` beside it.
- **Publish your fingerprint** with each release, so a person can compare it
  with the one Humus shows.

## The conversation

Humus and the program exchange JSON-RPC 2.0 messages, one per line, UTF-8, on
the program's standard input and output. A message is at most 1 MB. The names
are MCP's, so a program written with an MCP library already speaks most of it.
The libraries above do all of this; it is here for a program in another
language.

| From | Message | Means |
|---|---|---|
| Humus | `initialize` | The first message. `params`: `protocolVersion` (`"1"`), `clientInfo`, `api` (the Humus API version), `integration` (`id`, `version`, `folder`) and `settings`, every setting by key, typed, with its default when unset and `null` when it has none. Answer `{"protocolVersion": "1", "serverInfo": {...}}`; an error answer refuses the start, and its message is what the person reads. |
| Humus | `notifications/initialized` | After your answer to `initialize`. Commands follow. |
| Humus | `tools/call` | Run a command: `name` is its id, `arguments` its input. `_meta.progressToken` is the token to report progress with. `_meta.target` is where it was chosen: `on` (`slot`, `box`, `canvas`, or `settings` for an `options_from` list or a button), then `box`, `param` and `slot` when there is one, and `folder`, where a file answer should be written. |
| Humus | `notifications/cancelled` | The person pressed Stop on the call `requestId`. Answer that call, with anything; a program that does not within five seconds is stopped. |
| Humus | `humus/settingsChanged` | The person changed a setting; `settings` holds them all again. |
| program | `notifications/progress` | `progressToken`, `progress`, `total` and a `message` the card shows. |
| program | `notifications/message` | A log line in `data`, shown when Humus runs with `HUMUS_INTEGRATION_DEBUG` set. |
| program | `tools/call` | Call a Humus API operation: `name` is the operation, `arguments` its input. Only after `initialize`, within the manifest's `permissions`, and at most 64 waiting at once. |
| either | `ping` | Answered with an empty result. |

A command's answer is MCP's tool result:

```json
{"jsonrpc": "2.0", "id": 7, "result": {
  "content": [{"type": "text", "text": "/path/to/tone-C4-sine.wav"}],
  "structuredContent": {"file": "/path/to/tone-C4-sine.wav"},
  "isError": false}}
```

A file answer names the file in `structuredContent.file`, or on the first line
of its text. A list for `options_from` is `structuredContent.options`, each one
a value or `{"value": ..., "title": ...}`, or one value per line of text.

A setting with `options_from` may name a command in `"download"`: the window
then shows its options as rows with Download, progress and Stop, and runs the
command with `{"option": value}`. Report bytes with `call.progress(done, total)`,
look at `call.cancelled`, and return once the option can be used. In the list
each option may say `"downloaded"`, `"bytes"` (what is left to fetch),
`"runs": false`, `"can_download": false` and `"page"`, the web page a refused
download offers to open.

Humus answers the program's own `tools/call` the same way: `content` holds the
operation's answer as text (JSON for most operations), and `isError` is true,
or the text starts with `error`, when it was refused. Use string ids for your
calls, such as `"p1"`, so they never meet the numbers Humus uses for its own.

What the program writes to standard error is kept, the last 20 lines: when it
stops unexpectedly, its last line is the reason the person reads. Standard
output carries only messages. A program that crashes three times in a minute
rests until the person switches its integration back on.
