
#include "aml_parser.h"

#define AML_OP_NAME    0x08
#define AML_OP_SCOPE   0x10
#define AML_OP_METHOD  0x14
#define AML_OP_EXT     0x5B
#define AML_EXT_DEVICE 0x82

#define AML_MAX_PARSE_DEPTH 64



bool aml_parser_package(
    aml_reader_t *reader,
    aml_reader_t *package
) {
    if (reader == NULL || package == NULL)
        return false;

    size_t start = reader->position;

    uint32_t length;

    if (!aml_read_pkg_length(reader, &length))
        return false;

    size_t length_bytes = reader->position - start;

    if (length < length_bytes)
        return false;

    size_t body_length = length - length_bytes;

    if (body_length > aml_remaining(reader))
        return false;

    if (!aml_reader_init(
            package,
            reader->data + reader->position,
            body_length))
        return false;

    reader->position += body_length;

    return true;
}


aml_parse_result_t aml_parse_scope(
    aml_parser_t *parser
) {
    if (parser == NULL)
        return AML_PARSE_INVALID;

    if (parser->depth >= AML_MAX_PARSE_DEPTH)
        return AML_PARSE_INVALID;

    aml_reader_t package;

    if (!aml_parser_package(
            &parser->reader,
            &package))
        return AML_PARSE_INVALID;

    aml_name_t name;

    if (!aml_read_name(&package, &name))
        return AML_PARSE_INVALID;

    /*
     * A ScopeOp opens an existing namespace scope.
     * It does not automatically create one.
     */
    aml_node_t *scope = aml_namespace_resolve(
        parser->scope,
        &name
    );

    if (scope == NULL)
        return AML_PARSE_UNSUPPORTED;

    /*
     * Parse the TermList inside the scope.
     */
    aml_parser_t nested = {
        .reader = package,
        .scope = scope,
        .depth = parser->depth + 1
    };

    return aml_parse_table(&nested);
}



bool aml_parser_init(
    aml_parser_t *parser,
    const uint8_t *data,
    size_t length,
    aml_node_t *scope
) {
    if (parser == NULL || scope == NULL)
        return false;

    if (!aml_reader_init(&parser->reader, data, length))
        return false;

    parser->scope = scope;
    parser->depth = 0;

    return true;
}

aml_parse_result_t aml_parse_definition(
    aml_parser_t *parser
) {
    if (parser == NULL)
        return AML_PARSE_INVALID;

    uint8_t opcode;

    if (!aml_peek_u8(&parser->reader, &opcode))
        return AML_PARSE_END;

    switch (opcode) {
        case AML_OP_NAME:
            /*
             * TODO:
             * Decode NameString and DataRefObject.
             */
            return AML_PARSE_UNSUPPORTED;


		case AML_OP_SCOPE:
			if (!aml_skip(&parser->reader, 1))
				return AML_PARSE_INVALID;

			return aml_parse_scope(parser);


        case AML_OP_METHOD:
            /*
             * TODO:
             * Store method body for later execution.
             */
            return AML_PARSE_UNSUPPORTED;

        case AML_OP_EXT:
            /*
             * TODO:
             * Decode extended opcode.
             */
            return AML_PARSE_UNSUPPORTED;

        default:
            return AML_PARSE_UNSUPPORTED;
    }
}

aml_parse_result_t aml_parse_table(
    aml_parser_t *parser
) {
    if (parser == NULL)
        return AML_PARSE_INVALID;

    while (aml_remaining(&parser->reader) > 0) {
        size_t previous =
            parser->reader.position;

        aml_parse_result_t result =
            aml_parse_definition(parser);

        if (result != AML_PARSE_OK)
            return result;

        /*
         * Prevent an infinite loop if a
         * parser accidentally succeeds
         * without consuming input.
         */
        if (parser->reader.position <= previous)
            return AML_PARSE_INVALID;
    }

    return AML_PARSE_OK;
}
