#include <pg_query.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "parse_opts_tests.c"

int main() {
  size_t i;
  bool ret_code = 0;

  for (i = 0; tests[i]; i += 3) {
    PgQueryParseMode mode = atoi(tests[i+1]);
    PgQueryParseResult result = pg_query_parse_opts(tests[i], mode);

		if (result.error) {
			ret_code = -1;
			printf("%s\n", result.error->message);
		} else if (strcmp(result.parse_tree, tests[i + 2]) == 0) {
      printf(".");
    } else {
      ret_code = -1;
      printf("INVALID result for \"%s\" with %d mode\nexpected: %s\n  actual:  %s\n", tests[i], mode, tests[i + 2], result.parse_tree);
    }

    pg_query_free_parse_result(result);
  }

  /* A failed parse with options must not change how later calls tokenize */
  {
    PgQueryParseResult failed = pg_query_parse_opts("SELECT 'a' +", PG_QUERY_DISABLE_STANDARD_CONFORMING_STRINGS);
    PgQueryNormalizeResult norm = pg_query_normalize("SELECT 'a\\' , 'b'");

    if (failed.error == NULL) {
      ret_code = -1;
      printf("expected an error for the failing parse\n");
    } else if (norm.error != NULL || strcmp(norm.normalized_query, "SELECT $1 , $2") != 0) {
      ret_code = -1;
      printf("INVALID normalize result after a failed parse with options\nexpected: SELECT $1 , $2\n  actual:  %s\n",
             norm.error ? norm.error->message : norm.normalized_query);
    } else {
      printf(".");
    }

    pg_query_free_parse_result(failed);
    pg_query_free_normalize_result(norm);
  }

  printf("\n");

  pg_query_exit();

  return ret_code;
}
