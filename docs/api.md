# Local Compiler API

The first local API adapter is `backend/server.py`. It binds only to `127.0.0.1:8765` and accepts `POST /api/compile` with JSON `{ "source": "...Mini-C source..." }`. Source input is limited to 256,000 bytes. It returns `ok`, `diagnostics`, and, on success, `ast`, `tokens`, `symbols`, `ir`, and `assembly`. Stage text is returned as plain text; AST is a JSON object.

Run `make`, then `python3 backend/server.py`. The API is an adapter around the C++ compiler CLI; compiler behavior remains in the C++ engine.
