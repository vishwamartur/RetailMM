# RetailMM

A risk-first, inventory-aware spot market-making research engine in C++20.

> **Safety status:** paper trading only. This repository does not submit live orders. Do not add exchange API keys, secrets, or account credentials to Git.

## Initial target

- Exchange: Delta Exchange India
- Instrument candidate: BTC_INR spot (confirm current product availability, tick size, quantity step, minimum notional, fees and API permissions before connecting)
- Development platform: Windows 10/11, Visual Studio 2022 or CMake + Ninja
- Starting capital: INR 20,000
- Strategy objective: earn the bid/ask spread while limiting inventory exposure

- Added a checksum-gated Delta book pipeline: strategy-facing depth is published only after raw-string CRC32 validation; checksum or sequence failures invalidate both book mirrors.

## Current scope

The current version includes a C++20 project, baseline risk manager, inventory-aware quote calculator, validated local order book, and a Delta ob_updates decoder. The decoder preserves exact raw price/size strings and parses the exchange checksum; DeltaRawOrderBook maintains a sorted raw-string mirror, applies contiguous snapshots/deltas, and verifies CRC32 after every update. The live TLS WebSocket transport, feed/session wiring, live product discovery, order management, and live trading are not implemented.

## Build on Windows

Install Visual Studio 2022 with **Desktop development with C++**, CMake, and Git.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
.uild\Release\retailmm.exe
```

If using Ninja:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
.uild\retailmm.exe
```

## Safety defaults

- Live trading is not implemented.
- No leverage or borrowing.
- Maximum inventory and order notional are bounded by configuration.
- Daily loss limit and stale-market-data guard are part of the risk layer.
- The engine must stop quoting on invalid data, risk-limit breach, or loss of market-data freshness.
- Fees, applicable taxes, and adverse-selection allowance must be included before deciding a quote is profitable.

## Before any real-money deployment

1. Verify Delta Exchange India's current BTC_INR spot market and API documentation.
2. Confirm product status, price tick, quantity step, minimum order value, maker/taker fees, rate limits, and post-only behavior.
3. Obtain and review historical order-book and trade data; candle-only backtests are insufficient for queue/fill realism.
4. Run event-driven replay with fees, partial fills, latency, and conservative queue assumptions.
5. Paper trade for at least 14 days and reconcile simulated fills against market data.
6. Review Indian VDA tax/TDS treatment with a qualified tax professional.

## Repository layout

- `include/retailmm/`: core types and risk interfaces
- `src/`: executable and implementation
- `config/`: safe example configuration
- `tests/`: dependency-free smoke tests
- `docs/`: design notes

## Configuration

Copy `config/retailmm.example.json` to a local configuration file and adjust limits only after testing. Local secrets/configuration files are ignored by Git. This project currently does not read exchange credentials or connect to an exchange.

## License

No license has been selected yet. All rights remain with the copyright holder until a license is added.
