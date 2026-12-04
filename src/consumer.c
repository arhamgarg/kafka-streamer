#include <glib.h>
#include <librdkafka/rdkafka.h>

#include "common.c"

static volatile sig_atomic_t run = 1;

static void stop(int sig) { run = 0; }

int main(int argc, char **argv) {
  rd_kafka_t *consumer;
  rd_kafka_conf_t *conf;
  rd_kafka_resp_err_t err;
  char errstr[512];

  char *brokers = "127.0.0.1:9092";
  char *topic = "stock_trades";

  GOptionEntry entries[] = {
      {"brokers", 'b', 0, G_OPTION_ARG_STRING, &brokers,
       "Kafka bootstrap servers (default 127.0.0.1:9092)", "HOST:PORT"},
      {"topic", 't', 0, G_OPTION_ARG_STRING, &topic,
       "Topic to consume from (default stock_trades)", "NAME"},
      G_OPTION_ENTRY_NULL};

  parse_options(&argc, &argv, entries,
                "Print every message on a Kafka topic until Ctrl+C.");

  conf = rd_kafka_conf_new();

  set_config(conf, "bootstrap.servers", brokers);

  set_config(conf, "group.id", "kafka-streamer");
  set_config(conf, "auto.offset.reset", "earliest");

  consumer = rd_kafka_new(RD_KAFKA_CONSUMER, conf, errstr, sizeof(errstr));

  if (!consumer) {
    g_error("Failed to create new consumer: %s", errstr);
    return 1;
  }

  rd_kafka_poll_set_consumer(consumer);

  conf = NULL;

  rd_kafka_topic_partition_list_t *subscription =
      rd_kafka_topic_partition_list_new(1);

  rd_kafka_topic_partition_list_add(subscription, topic, RD_KAFKA_PARTITION_UA);

  err = rd_kafka_subscribe(consumer, subscription);

  if (err) {
    g_error("Failed to subscribe to %d topics: %s", subscription->cnt,
            rd_kafka_err2str(err));
    rd_kafka_topic_partition_list_destroy(subscription);
    rd_kafka_destroy(consumer);

    return 1;
  }

  rd_kafka_topic_partition_list_destroy(subscription);

  signal(SIGINT, stop);

  int status = 0;
  gboolean idle = FALSE;

  while (run) {
    rd_kafka_message_t *message = rd_kafka_consumer_poll(consumer, 500);

    if (!message) {
      if (!idle) {
        g_message("Waiting for messages...");
        idle = TRUE;
      }
      continue;
    }

    idle = FALSE;

    if (message->err == RD_KAFKA_RESP_ERR_UNKNOWN_TOPIC_OR_PART) {
      g_message("Waiting for topic \"%s\" to exist...", topic);
    } else if (message->err &&
               message->err != RD_KAFKA_RESP_ERR__PARTITION_EOF) {
      g_message("Consumer error: %s", rd_kafka_message_errstr(message));
      status = 1;
      run = 0;
    } else if (!message->err) {
      g_message("%.*s", (int)message->len, (const char *)message->payload);
    }

    rd_kafka_message_destroy(message);
  }

  g_message("Closing consumer");
  rd_kafka_consumer_close(consumer);

  rd_kafka_destroy(consumer);

  return status;
}
