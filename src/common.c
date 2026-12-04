#include <glib.h>
#include <librdkafka/rdkafka.h>

static void set_config(rd_kafka_conf_t *conf, char *key, char *value) {
  char errstr[512];
  rd_kafka_conf_res_t res;

  res = rd_kafka_conf_set(conf, key, value, errstr, sizeof(errstr));

  if (res != RD_KAFKA_CONF_OK) {
    g_error("Unable to set config: %s", errstr);
    exit(1);
  }
}

static void parse_options(int *argc, char ***argv, const GOptionEntry *entries,
                          const char *summary) {
  GError *error = NULL;
  GOptionContext *context = g_option_context_new(NULL);

  g_option_context_set_summary(context, summary);
  g_option_context_add_main_entries(context, entries, NULL);

  if (!g_option_context_parse(context, argc, argv, &error)) {
    g_printerr("%s\n", error->message);
    exit(2);
  }

  g_option_context_free(context);
}
