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

  conf = rd_kafka_conf_new();

  set_config(conf, "bootstrap.servers", "localhost:9092");

  set_config(conf, "group.id", "kafka-streamer");
  set_config(conf, "auto.offset.reset", "earliest");

  consumer = rd_kafka_new(RD_KAFKA_CONSUMER, conf, errstr, sizeof(errstr));

  if (!consumer) {
    g_error("Failed to create new consumer: %s", errstr);
    return 1;
  }

  rd_kafka_poll_set_consumer(consumer);

  conf = NULL;

  const char *topic = "stock_trades";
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

  while (run) {
    rd_kafka_message_t *message = rd_kafka_consumer_poll(consumer, 500);

    if (!message) {
      g_message("Waiting...");
      continue;
    }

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
