# MCP server

Lets an AI client on this computer change the open patch while it plays. Ask
it in your own words and it adds boxes, cords, notes and mixes in Humus as you
listen. It comes with Humus, so there is nothing to install in Humus itself.

## Get an AI client

Any AI client that speaks MCP and can reach a server by its address works,
whether it runs in a terminal, in a desktop app or in a code editor. Install
it the way its own page describes. A client that can only start a program on
its own does not connect to Humus yet.

## Set it up in Humus

1. Open **Settings ▸ Integrations**. The **MCP server** is built in and listed
   first.
2. Press the switch at the right of its card to switch it on. The line under
   it says **Listening at** and the address, which is
   `http://127.0.0.1:9178/mcp` unless you change its **Port**.
3. Press **Copy address** and add the address to your client wherever it adds
   an MCP server by its address. The guide's
   [AI clients](https://humus.art/docs/guide/mcp) page has the command for the
   clients it knows.

## Use it

Ask the client in your own words: "add a bass and put it in the mixer",
"write eight bars that fit the drums", "mute the pad, solo the bass". It does
it in Humus while the music plays. Every request that changes the patch is one
step of **Edit ▸ Undo**, however much it touched, and the client can ask Humus
to undo too.

The server answers only programs on this computer, never the network, and a
web page cannot reach it. Humus sends nothing anywhere: your client talks to
its own model the way it always does. The Humus plugin inside other music
software has no MCP server.

## When it does not work

- **Not listening: the port is in use by another app**: press the gear on its
  card and choose another **Port**. The server moves there, and your client
  needs the new address.
- **The client cannot connect**: check the server is switched on, and that
  the address in the client is the one **Copy address** gave, `/mcp`
  included.
