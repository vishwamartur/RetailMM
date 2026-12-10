# Architecture and rollout gates

## Components

1. **Market data adapter (future):** public WebSocket client that normalizes exchange messages into snapshot and delta structures.
2. **Book validator (implemented core):** bounded local L2 book, snapshot replacement, atomic incremental updates, sequence predecessor checks, crossed-book rejection, staleness checks, and invalidation after uncertain state.
3. **Fair-value estimator (future):** mid-price and microprice; optionally incorporate top-of-book imbalance.
4. **Spread engine (future):** quote only when spread can cover maker fees, expected adverse selection, volatility buffer, and operational margin.
5. **Inventory controller (future):** skew quote center against inventory so the strategy naturally reduces unwanted exposure.
6. **Risk manager (implemented baseline):** market freshness, order notional, inventory, daily loss and drawdown gates.
7. **Paper order manager (future):** simulate queue position, latency, partial fills, cancels, and exchange acknowledgements.
8. **Reconciliation and telemetry (future):** compare local state to exchange state; log every decision and maintain auditable P&L.

## Core safety invariants

- No order may be emitted from stale or invalid market data.
- No short inventory, leverage, or borrowing in the initial spot strategy.
- No quote may exceed configured order or inventory limits.
- Stop quoting after daily loss/drawdown limits or state reconciliation failures.
- Do not quote if estimated edge after fees and adverse-selection allowance is non-positive.
- Exchange connectivity must not be added until current product metadata and API behavior are verified.

## Capital and limits

The example configuration is deliberately conservative and illustrative, not a return forecast. With INR 20,000 capital, the initial strategy should keep most funds unused until paper results establish realistic fill rates and inventory behavior. Exchange minimum order value, fees, taxes, and market liquidity may make the proposed order size uneconomic.

## Validation sequence

1. Unit tests for risk logic.
2. Deterministic market-data replay.
3. Event-driven simulation using order-book updates and trades.
4. Conservative queue and latency modeling; include partial fills and cancels.
5. Out-of-sample evaluation across different volatility regimes.
6. At least 14 days of paper trading with daily reconciliation.
7. Manual review of all safety gates before considering any live integration.

## Important limitation

The initial risk manager is a guardrail scaffold, not a complete production risk system. It does not yet reserve balances across open orders, model fees/taxes, validate exchange quantity increments, or reconcile fills. Those must be implemented and tested before even paper execution is treated as realistic.
