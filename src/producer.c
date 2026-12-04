#include <glib.h>
#include <librdkafka/rdkafka.h>

#include "common.c"

#define ARR_SIZE(arr) (sizeof((arr)) / sizeof((arr[0])))

static void dr_msg_cb(rd_kafka_t *kafka_handle,
                      const rd_kafka_message_t *rkmessage, void *opaque) {
  if (rkmessage->err) {
    g_error("Message delivery failed: %s", rd_kafka_err2str(rkmessage->err));
  }
}

int main(int argc, char **argv) {
  rd_kafka_t *producer;
  rd_kafka_conf_t *conf;
  rd_kafka_resp_err_t err;
  char errstr[512];

  char *brokers = "127.0.0.1:9092";
  char *topic = "stock_trades";
  int message_count = 10;
  gboolean quiet = FALSE;

  GOptionEntry entries[] = {
      {"brokers", 'b', 0, G_OPTION_ARG_STRING, &brokers,
       "Kafka bootstrap servers (default 127.0.0.1:9092)", "HOST:PORT"},
      {"topic", 't', 0, G_OPTION_ARG_STRING, &topic,
       "Topic to produce to (default stock_trades)", "NAME"},
      {"count", 'n', 0, G_OPTION_ARG_INT, &message_count,
       "Number of trades to send (default 10)", "N"},
      {"quiet", 'q', 0, G_OPTION_ARG_NONE, &quiet,
       "Print only the summary, not each trade", NULL},
      G_OPTION_ENTRY_NULL};

  parse_options(&argc, &argv, entries,
                "Send random stock trades to a Kafka topic, then print the "
                "throughput.");

  if (message_count < 1) {
    g_printerr("--count must be at least 1\n");
    return 2;
  }

  conf = rd_kafka_conf_new();

  set_config(conf, "bootstrap.servers", brokers);

  set_config(conf, "acks", "all");

  rd_kafka_conf_set_dr_msg_cb(conf, dr_msg_cb);

  producer = rd_kafka_new(RD_KAFKA_PRODUCER, conf, errstr, sizeof(errstr));

  if (!producer) {
    g_error("Failed to create new producer: %s", errstr);
    return 1;
  }

  conf = NULL;

  const char *sides[] = {"Buy", "Sell"};
  const char *symbols[] = {"AAPL", "AMZN", "GOOG", "META",
                           "MSFT", "NVDA", "TSLA"};

  gint64 start = g_get_monotonic_time();

  for (int i = 0; i < message_count; i++) {
    const char *side = sides[g_random_int_range(0, ARR_SIZE(sides))];
    const char *symbol = symbols[g_random_int_range(0, ARR_SIZE(symbols))];

    int quantity = g_random_int_range(1, 5001);
    int price = g_random_int_range(10, 510);

    char message[256];
    snprintf(message, sizeof(message), "%s %d %s @ %d", side, quantity, symbol,
             price);

    size_t message_len = strlen(message);

    while ((err = rd_kafka_producev(
                producer, RD_KAFKA_V_TOPIC(topic),
                RD_KAFKA_V_MSGFLAGS(RD_KAFKA_MSG_F_COPY),
                RD_KAFKA_V_VALUE(message, message_len),
                RD_KAFKA_V_OPAQUE(NULL), RD_KAFKA_V_END)) ==
           RD_KAFKA_RESP_ERR__QUEUE_FULL) {
      rd_kafka_poll(producer, 100);
    }

    if (err) {
      g_error("Failed to produce to topic %s: %s", topic,
              rd_kafka_err2str(err));
      return 1;
    } else if (!quiet) {
      g_message("%s", message);
    }

    rd_kafka_poll(producer, 0);
  }

  g_message("Flushing final messages..");
  rd_kafka_flush(producer, 60 * 1000);

  if (rd_kafka_outq_len(producer) > 0) {
    g_error("%d message(s) were not delivered", rd_kafka_outq_len(producer));
  }

  double seconds = (g_get_monotonic_time() - start) / (double)G_USEC_PER_SEC;

  g_message("%d trade events produced to topic \"%s\" in %.3f s (%.0f "
            "messages/s).",
            message_count, topic, seconds, message_count / seconds);

  rd_kafka_destroy(producer);

  return 0;
}
