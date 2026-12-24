# LLMs

Answers the AI Assistant, writes presets from words and makes Sample Lab's
recipes, with a model server you run on this computer or on another one on
your network: Ollama, or another server that speaks the common chat format,
such as LM Studio, llama.cpp, vLLM or Jan. It comes with Humus and is on from
the start.

## Get a model server

- **Ollama**: install it from [its page](https://ollama.com/download), then
  pull a model that can use tools, which the AI Assistant needs:

  ```
  ollama pull <model>
  ```

  Ollama's model library marks the models that can use tools.
- **Another server**: install it the way its own page describes, load a model
  that can use tools, and start its server.

## Set it up in Humus

1. Open **Settings ▸ Integrations** and press the gear on the **LLMs** card.
2. Choose the **Server**: **Ollama**, or another server.
3. Check its **Address**: `http://localhost:11434` for Ollama, and for another
   server one that ends in `/v1`, such as `http://localhost:1234/v1`. Press
   **Test** beside it: it says whether the server answers and fills the
   **Model** list.
4. Open the AI Assistant (**Control ▸ Generative AI ▸ Assistant...**) and
   choose a model under **Answered by**, at its top. No model is chosen for
   you, and the list greys out a model that cannot use tools.

## Use it

Ask the AI Assistant in your own words. The same choice writes a preset from
**Generate with AI** in a preset strip's menu, and makes Sample Lab's
built-in recipes.

- **Think before answering** (Ollama only) lets the model reason before each
  answer: patches come out better, and answers come several times slower. A
  model that cannot think ignores it.
- **Context length** is how much of a conversation the model keeps, in
  tokens. The assistant needs about 8000 for its instructions and the list of
  organisms, so 16384 leaves room to work. More takes more memory. Another
  server keeps the length it was started with, so set the same number here.

Your words go only to the server at the address you set.

## When it does not work

- **The dot beside Answered by is amber**: the banner under it says why, with
  the button that fixes it: the server is off, lacks the model or is not
  answering.
- **Model stays empty after Test**: the server has no model yet. Pull or load
  one, then press **Reload** beside **Model**.
- **The assistant builds patches badly**: tick **Think before answering**, or
  choose a larger model.
- **A long conversation forgets how it began**: raise **Context length**.
