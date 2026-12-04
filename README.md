# Kafka Streamer

A Kafka producer and consumer in C, built on `librdkafka` and GLib. The producer sends random stock trades, such as `Buy 852 TSLA @ 387`, to the `stock_trades` topic, then prints its throughput. The consumer prints every message on that topic until it is terminated.

![The producer sends 10 trades, then the consumer prints the same 10](docs/demo.gif)

## Install the libraries

On macOS:

```bash
brew install pkg-config librdkafka glib
```

On Debian-based distros:

```bash
sudo apt install build-essential pkg-config librdkafka-dev libglib2.0-dev
```

## Build

```bash
make -C src
```

This builds `src/producer` and `src/consumer`.

## Run

1. Start a single Kafka broker on `127.0.0.1:9092`:

   ```bash
   docker compose up -d --wait
   ```

2. Start the consumer. It waits until the topic exists.

   ```bash
   ./src/consumer
   ```

3. In a second terminal, send 10 trades:

   ```bash
   ./src/producer
   ```

   The consumer prints the same 10 trades.

4. Stop the consumer, then stop the broker:

   ```bash
   docker compose down
   ```

Both programs take `--brokers` and `--topic`. The producer also takes `--count` for the number of trades and `--quiet` to print only the summary. Run either with `--help` for details.

## Throughput

The producer sends 1 million trades with `acks=all` at a median of about 717,000 messages per second. Over 5 runs it ranged from 372,000 to 834,000, and every run added exactly 1,000,000 messages to the topic. The producer used about 1 s of CPU per run while the broker stayed under half a core.

Machine: Apple M5 with 24 GB of RAM, Kafka 3.9.0 in a Colima VM with 4 CPUs and 4 GB, `librdkafka` 2.16.0. To measure it yourself:

```bash
for i in 1 2 3 4 5; do ./src/producer --topic bench --count 1000000 --quiet; done
```

Regenerate the demo GIF with `vhs docs/demo.tape` against a fresh broker.
