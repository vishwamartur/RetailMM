# Delta Exchange India integration notes

Source of truth: [Delta Exchange API documentation](https://docs.delta.exchange/).

## Confirmed documentation-level facts

- Spot products are traded directly against INR.
- The documentation lists BTC_INR, ETH_INR, SOL_INR and XRP_INR as spot symbols.
- Spot uses the same REST endpoints and WebSocket channels as other products.
- The current live spot-product discovery request is:
  `GET https://api.india.delta.exchange/v2/products?contract_types=spot&states=live`
- The REST L2 snapshot endpoint is:
  `GET /v2/l2orderbook/{symbol}`
- The documented public WebSocket endpoint is:
  `wss://public-socket.india.delta.exchange`
- The `ob_updates` channel supplies an initial snapshot followed by incremental book updates; its documented publish interval is 100 ms, and update messages are emitted when the book changes.

## Required runtime discovery

Do not hardcode market rules from examples or old documentation. At startup, the future adapter must query the live products endpoint and verify that BTC_INR is currently live and has `contract_type=spot`. Parse and persist the exchange-provided tick size, quantity step, minimum order size/notional, and trading status if present in the live product response. Refuse to initialize if any required field is absent or invalid.

## WebSocket book safety

The future adapter must:
1. Connect only to the documented India public endpoint.
2. Subscribe to `ob_updates` for the exact verified symbol.
3. Require a valid initial snapshot before marking the book usable.
4. Apply incremental updates according to the current documented message schema.
5. Detect sequence gaps, malformed levels, crossed books, reconnects, and stale data.
6. Invalidate the book and request a fresh snapshot after any uncertain state.
7. Use monotonic receive timestamps for local staleness checks.

## Not yet implemented

No HTTP client, WebSocket client, signing/authentication, order endpoint, or live trading path exists in this repository. Public market-data connectivity should be added only after the product response and complete WebSocket payload schema have been tested against the current API. Private trading endpoints must remain out of scope until paper execution and reconciliation are validated.
