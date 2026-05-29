FROM rust:nightly-slim AS builder
WORKDIR /app
COPY . .
RUN cargo build --release --locked

FROM debian:bookworm-slim
WORKDIR /app
COPY --from=builder /app/target/release/S_Backtest .
COPY --from=builder /app/target/release/S_Real .
COPY --from=builder /app/target/release/S_Futuretest .
COPY config/ ./config/
CMD ["./S_Backtest"]
