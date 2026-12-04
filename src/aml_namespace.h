
#ifndef REDUX_AML_NAMESPACE_H
#define REDUX_AML_NAMESPACE_H

#include "aml.h"

#define AML_MAX_NODES 1024

typedef enum {
    AML_OBJECT_UNINITIALIZED,
    AML_OBJECT_SCOPE,
    AML_OBJECT_DEVICE,
    AML_OBJECT_METHOD,
    AML_OBJECT_INTEGER,
    AML_OBJECT_STRING,
    AML_OBJECT_PACKAGE,
    AML_OBJECT_BUFFER,
    AML_OBJECT_ALIAS,
    AML_OBJECT_OPERATION_REGION,
    AML_OBJECT_FIELD
} aml_object_type_t;

typedef struct aml_node {
    char name[5];

    aml_object_type_t type;

    struct aml_node *parent;
    struct aml_node *first_child;
    struct aml_node *next_sibling;

    union {
        uint64_t integer;

        struct {
            const char *data;
            size_t length;
        } string;

        struct {
            const uint8_t *aml;
            size_t length;
            uint8_t argument_count;
            bool serialized;
            uint8_t sync_level;
        } method;

        struct {
            const uint8_t *aml;
            size_t length;
        } deferred;
    } value;

} aml_node_t;

void aml_namespace_init(void);

aml_node_t *aml_namespace_root(void);

aml_node_t *aml_namespace_find_child(
    aml_node_t *parent,
    const char name[4]
);

aml_node_t *aml_namespace_create(
    aml_node_t *parent,
    const char name[4],
    aml_object_type_t type
);

aml_node_t *aml_namespace_resolve(
    aml_node_t *scope,
    const aml_name_t *name
);

#endif
