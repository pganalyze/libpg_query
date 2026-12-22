#include <pg_query.h>
#include "protobuf/pg_query.upb.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

// Regression test for parse trees whose nodes have an unexpected type.
//
// pg_query_deparse_protobuf accepts a parse tree from the caller, so a node
// can have any type where the deparser expects e.g. an IndexElem or a sub-list.
// Each test parses a valid statement, replaces one node the deparser reads
// through a list with an Integer, and verifies the deparser's strict checks
// return an error instead of reading the Integer as the expected node type.
//
// This test requires the strict checks, i.e. a libpg_query built without
// PG_QUERY_DEPARSE_NO_STRICT_CHECKS.

static pg_query_Node *item(pg_query_Node **items, const size_t *n_items, size_t i)
{
	return i < *n_items ? items[i] : NULL;
}

// Each of these returns the node to replace in the given statement

static pg_query_Node *values_list(pg_query_Node *stmt, upb_Arena *arena)
{
	size_t n;
	pg_query_SelectStmt *select_stmt = pg_query_Node_mutable_select_stmt(stmt, arena);
	return item(pg_query_SelectStmt_mutable_values_lists(select_stmt, &n), &n, 0);
}

static pg_query_Node *first_target(pg_query_Node *stmt, upb_Arena *arena)
{
	size_t n;
	pg_query_SelectStmt *select_stmt = pg_query_Node_mutable_select_stmt(stmt, arena);
	pg_query_Node *target = item(pg_query_SelectStmt_mutable_target_list(select_stmt, &n), &n, 0);
	if (target == NULL)
		return NULL;
	return pg_query_ResTarget_mutable_val(pg_query_Node_mutable_res_target(target, arena), arena);
}

static pg_query_Node *json_array_element(pg_query_Node *stmt, upb_Arena *arena)
{
	size_t n;
	pg_query_Node *target = first_target(stmt, arena);
	if (target == NULL)
		return NULL;
	pg_query_JsonArrayConstructor *json_array = pg_query_Node_mutable_json_array_constructor(target, arena);
	return item(pg_query_JsonArrayConstructor_mutable_exprs(json_array, &n), &n, 0);
}

static pg_query_Node *json_object_element(pg_query_Node *stmt, upb_Arena *arena)
{
	size_t n;
	pg_query_Node *target = first_target(stmt, arena);
	if (target == NULL)
		return NULL;
	pg_query_JsonObjectConstructor *json_object = pg_query_Node_mutable_json_object_constructor(target, arena);
	return item(pg_query_JsonObjectConstructor_mutable_exprs(json_object, &n), &n, 0);
}

static pg_query_Node *normalize_form(pg_query_Node *stmt, upb_Arena *arena)
{
	size_t n;
	pg_query_Node *target = first_target(stmt, arena);
	if (target == NULL)
		return NULL;
	pg_query_FuncCall *func_call = pg_query_Node_mutable_func_call(target, arena);
	return item(pg_query_FuncCall_mutable_args(func_call, &n), &n, 1);
}

static pg_query_Node *in_operator_name(pg_query_Node *stmt, upb_Arena *arena)
{
	size_t n;
	pg_query_SelectStmt *select_stmt = pg_query_Node_mutable_select_stmt(stmt, arena);
	pg_query_A_Expr *a_expr = pg_query_Node_mutable_a_expr(pg_query_SelectStmt_mutable_where_clause(select_stmt, arena), arena);
	return item(pg_query_A_Expr_mutable_name(a_expr, &n), &n, 0);
}

static pg_query_Node *range_function(pg_query_Node *stmt, upb_Arena *arena)
{
	size_t n;
	pg_query_SelectStmt *select_stmt = pg_query_Node_mutable_select_stmt(stmt, arena);
	pg_query_Node *from = item(pg_query_SelectStmt_mutable_from_clause(select_stmt, &n), &n, 0);
	if (from == NULL)
		return NULL;
	pg_query_RangeFunction *range_func = pg_query_Node_mutable_range_function(from, arena);
	return item(pg_query_RangeFunction_mutable_functions(range_func, &n), &n, 0);
}

static pg_query_Node *function_sql_body(pg_query_Node *stmt, upb_Arena *arena)
{
	pg_query_CreateFunctionStmt *create_function_stmt = pg_query_Node_mutable_create_function_stmt(stmt, arena);
	return pg_query_CreateFunctionStmt_mutable_sql_body(create_function_stmt, arena);
}

static pg_query_Node *aggregate_args(pg_query_Node *stmt, upb_Arena *arena)
{
	size_t n;
	pg_query_DefineStmt *define_stmt = pg_query_Node_mutable_define_stmt(stmt, arena);
	return item(pg_query_DefineStmt_mutable_args(define_stmt, &n), &n, 0);
}

static pg_query_Node *on_conflict_index_elem(pg_query_Node *stmt, upb_Arena *arena)
{
	size_t n;
	pg_query_InsertStmt *insert_stmt = pg_query_Node_mutable_insert_stmt(stmt, arena);
	pg_query_OnConflictClause *on_conflict = pg_query_InsertStmt_mutable_on_conflict_clause(insert_stmt, arena);
	pg_query_InferClause *infer = pg_query_OnConflictClause_mutable_infer(on_conflict, arena);
	return item(pg_query_InferClause_mutable_index_elems(infer, &n), &n, 0);
}

static pg_query_Node *drop_object(pg_query_Node *stmt, upb_Arena *arena)
{
	size_t n;
	pg_query_DropStmt *drop_stmt = pg_query_Node_mutable_drop_stmt(stmt, arena);
	return item(pg_query_DropStmt_mutable_objects(drop_stmt, &n), &n, 0);
}

static pg_query_Node *comment_domain_type(pg_query_Node *stmt, upb_Arena *arena)
{
	size_t n;
	pg_query_CommentStmt *comment_stmt = pg_query_Node_mutable_comment_stmt(stmt, arena);
	pg_query_List *object = pg_query_Node_mutable_list(pg_query_CommentStmt_mutable_object(comment_stmt, arena), arena);
	return item(pg_query_List_mutable_items(object, &n), &n, 0);
}

static pg_query_Node *stats_elem(pg_query_Node *stmt, upb_Arena *arena)
{
	size_t n;
	pg_query_CreateStatsStmt *create_stats_stmt = pg_query_Node_mutable_create_stats_stmt(stmt, arena);
	return item(pg_query_CreateStatsStmt_mutable_exprs(create_stats_stmt, &n), &n, 0);
}

static pg_query_Node *ts_config_dict(pg_query_Node *stmt, upb_Arena *arena)
{
	size_t n;
	pg_query_AlterTSConfigurationStmt *alter_stmt = pg_query_Node_mutable_alter_tsconfiguration_stmt(stmt, arena);
	return item(pg_query_AlterTSConfigurationStmt_mutable_dicts(alter_stmt, &n), &n, 0);
}

static pg_query_Node *publication_object(pg_query_Node *stmt, upb_Arena *arena)
{
	size_t n;
	pg_query_CreatePublicationStmt *create_publication_stmt = pg_query_Node_mutable_create_publication_stmt(stmt, arena);
	return item(pg_query_CreatePublicationStmt_mutable_pubobjects(create_publication_stmt, &n), &n, 0);
}

typedef struct {
	const char *query;
	pg_query_Node *(*find_node)(pg_query_Node *stmt, upb_Arena *arena);
	pg_query_Node_node_oneofcases node_type; // type of the node before it's replaced
} DeparseNodeTypeTest;

static const DeparseNodeTypeTest tests[] = {
	{"VALUES (1, 2)", values_list, pg_query_Node_node_list},
	{"SELECT JSON_ARRAY(1)", json_array_element, pg_query_Node_node_json_value_expr},
	{"SELECT JSON_OBJECT('a': 1)", json_object_element, pg_query_Node_node_json_key_value},
	{"SELECT normalize(x, NFC)", normalize_form, pg_query_Node_node_a_const},
	{"SELECT 1 WHERE a IN (1, 2)", in_operator_name, pg_query_Node_node_string},
	{"SELECT * FROM f()", range_function, pg_query_Node_node_list},
	{"CREATE FUNCTION f() RETURNS int LANGUAGE sql BEGIN ATOMIC SELECT 1; END", function_sql_body, pg_query_Node_node_list},
	{"CREATE AGGREGATE a(int) (sfunc = f, stype = int)", aggregate_args, pg_query_Node_node_list},
	{"INSERT INTO t (a) VALUES (1) ON CONFLICT (a) DO NOTHING", on_conflict_index_elem, pg_query_Node_node_index_elem},
	{"DROP TRIGGER trg ON tbl", drop_object, pg_query_Node_node_list},
	{"COMMENT ON CONSTRAINT c ON DOMAIN d IS 'x'", comment_domain_type, pg_query_Node_node_type_name},
	{"CREATE STATISTICS s ON a, b FROM t", stats_elem, pg_query_Node_node_stats_elem},
	{"ALTER TEXT SEARCH CONFIGURATION c ALTER MAPPING REPLACE a WITH b", ts_config_dict, pg_query_Node_node_list},
	{"CREATE PUBLICATION p FOR TABLE t", publication_object, pg_query_Node_node_publication_obj_spec},
};

static bool run_test(const DeparseNodeTypeTest *test)
{
	bool ok = false;
	upb_Arena *arena = upb_Arena_New();
	PgQueryProtobufParseResult parse_result = pg_query_parse_protobuf(test->query);
	PgQueryDeparseResult deparse_result = {0};
	pg_query_ParseResult *tree = NULL;
	pg_query_Node *node = NULL;

	// The unmodified tree must deparse
	if (parse_result.error == NULL)
		deparse_result = pg_query_deparse_protobuf(parse_result.parse_tree);
	if (parse_result.error == NULL && deparse_result.error == NULL)
		tree = pg_query_ParseResult_parse(parse_result.parse_tree.data, parse_result.parse_tree.len, arena);
	pg_query_free_deparse_result(deparse_result);

	if (tree != NULL)
	{
		size_t n_stmts;
		pg_query_RawStmt **stmts = pg_query_ParseResult_mutable_stmts(tree, &n_stmts);
		if (n_stmts == 1)
			node = test->find_node(pg_query_RawStmt_mutable_stmt(stmts[0], arena), arena);
	}

	if (node == NULL || pg_query_Node_node_case(node) != test->node_type)
	{
		printf("\nERROR finding the node to replace in \"%s\"\n", test->query);
	}
	else
	{
		PgQueryProtobuf protobuf;

		// Replace the node with an Integer, whose value would be read as e.g.
		// the length of a List or a field of the expected node type
		pg_query_Integer_set_ival(pg_query_Node_mutable_integer(node, arena), 1000000);
		protobuf.data = pg_query_ParseResult_serialize(tree, arena, &protobuf.len);

		deparse_result = pg_query_deparse_protobuf(protobuf);
		if (deparse_result.error && strstr(deparse_result.error->message, "unexpected node type") != NULL)
		{
			printf(".");
			ok = true;
		}
		else
		{
			printf("\nINVALID deparse result for \"%s\" with an Integer node, expected a node type error, got: %s\n",
				   test->query, deparse_result.error ? deparse_result.error->message : deparse_result.query);
		}
		pg_query_free_deparse_result(deparse_result);
	}

	pg_query_free_protobuf_parse_result(parse_result);
	upb_Arena_Free(arena);
	return ok;
}

int main()
{
	size_t i;
	int ret_code = 0;

	for (i = 0; i < sizeof(tests) / sizeof(tests[0]); i++)
	{
		if (!run_test(&tests[i]))
			ret_code = -1;
	}

	printf("\n");

	pg_query_exit();

	return ret_code;
}
