
#ifndef REDUX_AML_PARSER_H
#define REDUX_AML_PARSER_H

#include "aml.h"
#include "aml_namespace.h"



typedef enum {
    AML_PARSE_OK,
    AML_PARSE_END,
    AML_PARSE_UNSUPPORTED,
    AML_PARSE_INVALID,
    AML_PARSE_NO_MEMORY
} aml_parse_result_t;

typedef struct {
    aml_reader_t reader;
    aml_node_t *scope;
    size_t depth;
} aml_parser_t;

bool aml_parser_package(
    aml_reader_t *reader,
    aml_reader_t *package
);

aml_parse_result_t aml_parse_scope(
    aml_parser_t *parser
);

bool aml_parser_init(
    aml_parser_t *parser,
    const uint8_t *data,
    size_t length,
    aml_node_t *scope
);

aml_parse_result_t aml_parse_definition(
    aml_parser_t *parser
);

aml_parse_result_t aml_parse_table(
    aml_parser_t *parser
);

#endif
