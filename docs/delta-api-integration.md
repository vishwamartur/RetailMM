# Delta Exchange India market-data integration

Primary source: [Official Delta Exchange API documentation](https://docs.delta.exchange/).

## Public market-data protocol

- Public WebSocket endpoint: `wss://public-socket.india.delta.exchange`
- Spot symbol candidate: `BTC_INR`
- Order-book channel: `ob_updates`
- Subscribe with `type=subscribe`, channel name `ob_updates`, and the exact symbol in the symbols array.
- The channel sends an initial `action=snapshot`, followed by `action=update` messages.
- `a` contains asks and `b` contains bids; each level is [price, size].
- `seq` must increase by exactly one for every update. On a gap, resubscribe and start from a new snapshot.
- `action=error` means the client should resubscribe after a short delay.
- The exchange documents a CRC32 checksum over the top ten ask and bid levels.

## Implemented in this repository

- `DeltaBookDecoder` creates the exact-symbol `ob_updates` subscription JSON.
- It parses snapshot/update/error messages and ignores unrelated channel messages.
- It rejects unexpected symbols, malformed levels, non-positive prices, negative sizes, and missing/invalid sequence numbers.
- It normalizes Delta's sequence number into the existing internal book interface: previous ID = seq - 1, current ID = seq.
- The local `OrderBook` now requires a strictly contiguous sequence increment.
- Receive timestamps are supplied by the caller and should come from a monotonic local clock.

## Not yet implemented / required before production feed use

1. A real TLS WebSocket transport, reconnect loop, and heartbeat supervision.
2. CRC32 checksum generation and verification against the exchange `cs` field. Until this is implemented, sequence checks alone do not prove the local book exactly matches the exchange.
3. Live product discovery from `GET /v2/products?contract_types=spot&states=live`, verifying BTC_INR is live and parsing current tick/quantity/minimum constraints.
4. Runtime validation of the actual spot quantity units and level size semantics.
5. Integration test against a read-only public market-data session.

No credentials are needed for public market data. Do not create or commit trading keys. No private endpoints or live order submission are implemented.
