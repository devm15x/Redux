
#include "aml_namespace.h"

#include <libc\string.h>


#define AML_MAX_PACKAGE_ELEMENTS 32

typedef enum {
    AML_VALUE_INTEGER,
    AML_VALUE_STRING,
    AML_VALUE_PACKAGE,
    AML_VALUE_UNRESOLVED
} aml_value_type_t;

typedef struct aml_value aml_value_t;

struct aml_value {
    aml_value_type_t type;

    union {
        uint64_t integer;

        struct {
            const char *data;
            size_t length;
        } string;

        struct {
            aml_value_t *elements;
            size_t count;
        } package;
    } data;
};


static aml_node_t nodes[AML_MAX_NODES];
static size_t node_count = 0;

static aml_node_t *root = NULL;

static bool names_equal(
    const char a[4],
    const char b[4]
) {
    for (size_t i = 0; i < 4; i++) {
        if (a[i] != b[i])
            return false;
    }

    return true;
}

static aml_node_t *allocate_node(void) {
    if (node_count >= AML_MAX_NODES)
        return NULL;

    aml_node_t *node = &nodes[node_count++];

    memset(node, 0, sizeof(*node));

    return node;
}

void aml_namespace_init(void) {
    node_count = 0;

    root = allocate_node();

    if (root == NULL)
        return;

    root->name[0] = '\\';
    root->name[1] = '\0';
    root->type = AML_OBJECT_SCOPE;
}

aml_node_t *aml_namespace_root(void) {
    return root;
}

aml_node_t *aml_namespace_find_child(
    aml_node_t *parent,
    const char name[4]
) {
    if (parent == NULL || name == NULL)
        return NULL;

    aml_node_t *child = parent->first_child;

    while (child != NULL) {
        if (names_equal(child->name, name))
            return child;

        child = child->next_sibling;
    }

    return NULL;
}

aml_node_t *aml_namespace_create(
    aml_node_t *parent,
    const char name[4],
    aml_object_type_t type
) {
    if (parent == NULL || name == NULL)
        return NULL;

    /*
     * Don't create duplicate names
     * within the same scope.
     */
    if (aml_namespace_find_child(parent, name))
        return NULL;

    aml_node_t *node = allocate_node();

    if (node == NULL)
        return NULL;

    memcpy(node->name, name, 4);
    node->name[4] = '\0';

    node->type = type;
    node->parent = parent;

    node->next_sibling = parent->first_child;
    parent->first_child = node;

    return node;
}

aml_node_t *aml_namespace_resolve(
    aml_node_t *scope,
    const aml_name_t *name
) {
    if (root == NULL || name == NULL)
        return NULL;

    aml_node_t *current =
        name->rooted ? root : scope;

    if (current == NULL)
        return NULL;

    for (uint8_t i = 0;
         i < name->parent_count;
         i++) {

        if (current->parent == NULL)
            return NULL;

        current = current->parent;
    }

    for (uint16_t i = 0;
         i < name->segment_count;
         i++) {

        current = aml_namespace_find_child(
            current,
            name->segments[i]
        );

        if (current == NULL)
            return NULL;
    }

    return current;
}
