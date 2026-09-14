#include <induct/view.h>
#include <string.h>
#include <stdint.h>
#include <reduct/reduct.h>

#define INDUCT_WIDGET_STRING_MAX 32

typedef struct induct_widget_raw
{
    reduct_atom_t* id;
    reduct_list_t* children;
    induct_widget_props_t props;
} induct_widget_raw_t;

static inline reduct_schema_id_t induct_view_register_schema(reduct_t* reduct)
{
    static reduct_schema_t schema[] = {
        REDUCT_SCHEMA_FIELD("id", induct_widget_raw_t, id, ATOM),
        REDUCT_SCHEMA_FIELD("min-width", induct_widget_raw_t, props.minWidth, FLOAT),
        REDUCT_SCHEMA_FIELD("max-width", induct_widget_raw_t, props.maxWidth, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY("width", induct_widget_raw_t, props.width, FLOAT),
        REDUCT_SCHEMA_FIELD("min-height", induct_widget_raw_t, props.minHeight, FLOAT),
        REDUCT_SCHEMA_FIELD("max-height", induct_widget_raw_t, props.maxHeight, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY("height", induct_widget_raw_t, props.height, FLOAT),
        REDUCT_SCHEMA_FIELD("align-content", induct_widget_raw_t, props.alignContent, ATOM),
        REDUCT_SCHEMA_FIELD("align-self", induct_widget_raw_t, props.alignSelf, ATOM),
        REDUCT_SCHEMA_FIELD("flex-direction", induct_widget_raw_t, props.flexDirection, ATOM),
        REDUCT_SCHEMA_FIELD("flex-wrap", induct_widget_raw_t, props.flexWrap, ATOM),
        REDUCT_SCHEMA_FIELD("justify-content", induct_widget_raw_t, props.justifyContent, ATOM),
        REDUCT_SCHEMA_FIELD("flex-basis", induct_widget_raw_t, props.flexBasis, INT),
        REDUCT_SCHEMA_FIELD("flex-grow", induct_widget_raw_t, props.flexGrow, INT),
        REDUCT_SCHEMA_FIELD("flex-shrink", induct_widget_raw_t, props.flexShrink, INT),
        REDUCT_SCHEMA_FIELD_ARRAY("flex", induct_widget_raw_t, props.flex, INT),
        REDUCT_SCHEMA_FIELD("row-gap", induct_widget_raw_t, props.rowGap, FLOAT),
        REDUCT_SCHEMA_FIELD("column-gap", induct_widget_raw_t, props.columnGap, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY("gap", induct_widget_raw_t, props.gap, FLOAT),
        REDUCT_SCHEMA_FIELD("margin-left", induct_widget_raw_t, props.marginLeft, FLOAT),
        REDUCT_SCHEMA_FIELD("margin-top", induct_widget_raw_t, props.marginTop, FLOAT),
        REDUCT_SCHEMA_FIELD("margin-right", induct_widget_raw_t, props.marginRight, FLOAT),
        REDUCT_SCHEMA_FIELD("margin-bottom", induct_widget_raw_t, props.marginBottom, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY("margin", induct_widget_raw_t, props.margin, FLOAT),
        REDUCT_SCHEMA_FIELD("padding-left", induct_widget_raw_t, props.paddingLeft, FLOAT),
        REDUCT_SCHEMA_FIELD("padding-top", induct_widget_raw_t, props.paddingTop, FLOAT),
        REDUCT_SCHEMA_FIELD("padding-right", induct_widget_raw_t, props.paddingRight, FLOAT),
        REDUCT_SCHEMA_FIELD("padding-bottom", induct_widget_raw_t, props.paddingBottom, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY("padding", induct_widget_raw_t, props.padding, FLOAT),
        REDUCT_SCHEMA_FIELD("border-color-left", induct_widget_raw_t, props.borderColorLeft, INT),
        REDUCT_SCHEMA_FIELD("border-color-top", induct_widget_raw_t, props.borderColorTop, INT),
        REDUCT_SCHEMA_FIELD("border-color-right", induct_widget_raw_t, props.borderColorRight, INT),
        REDUCT_SCHEMA_FIELD("border-color-bottom", induct_widget_raw_t, props.borderColorBottom, INT),
        REDUCT_SCHEMA_FIELD_ARRAY("border-color", induct_widget_raw_t, props.borderColor, INT),
        REDUCT_SCHEMA_FIELD("border-radius-top-left", induct_widget_raw_t, props.borderRadiusTopLeft, FLOAT),
        REDUCT_SCHEMA_FIELD("border-radius-top-right", induct_widget_raw_t, props.borderRadiusTopRight, FLOAT),
        REDUCT_SCHEMA_FIELD("border-radius-bottom-right", induct_widget_raw_t, props.borderRadiusBottomRight, FLOAT),
        REDUCT_SCHEMA_FIELD("border-radius-bottom-left", induct_widget_raw_t, props.borderRadiusBottomLeft, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY("border-radius", induct_widget_raw_t, props.borderRadius, FLOAT),
        REDUCT_SCHEMA_FIELD("border-width-left", induct_widget_raw_t, props.borderWidthLeft, FLOAT),
        REDUCT_SCHEMA_FIELD("border-width-top", induct_widget_raw_t, props.borderWidthTop, FLOAT),
        REDUCT_SCHEMA_FIELD("border-width-right", induct_widget_raw_t, props.borderWidthRight, FLOAT),
        REDUCT_SCHEMA_FIELD("border-width-bottom", induct_widget_raw_t, props.borderWidthBottom, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY("border-width", induct_widget_raw_t, props.borderWidth, FLOAT),
        REDUCT_SCHEMA_FIELD("background", induct_widget_raw_t, props.background.argb, UINT),
        REDUCT_SCHEMA_FIELD("children", induct_widget_raw_t, children, LIST)
    };

    return reduct_schema_new(reduct, sizeof(schema) / sizeof(schema[0]), schema);
}

static inline void induct_view_parse(reduct_t* reduct, induct_widget_t* root, reduct_handle_t handle, induct_widget_raw_t* out)
{
    assert(reduct != NULL);
    assert(root != NULL);
    assert(out != NULL);

    static bool registered = false;
    static reduct_schema_id_t schemaId;
    if (!registered)
    {
        schemaId = induct_view_register_schema(reduct);
        registered = true;
    }

    memset(out, 0, sizeof(induct_widget_raw_t));

    out->id = NULL;
    out->children = NULL;
    out->props.minWidth = 0;
    out->props.maxWidth = DBL_MAX;
    out->props.minHeight = 0;
    out->props.maxHeight = DBL_MAX;
    out->props.alignContent = root->ctx->stretch;
    out->props.alignSelf = root->ctx->stretch;
    out->props.flexDirection = root->ctx->row;
    out->props.flexWrap = root->ctx->nowrap;
    out->props.justifyContent = root->ctx->flexStart;
    out->props.flexBasis = 0;
    out->props.flexGrow = 0;
    out->props.flexShrink = 1;

    reduct_schema_apply(reduct, schemaId, handle, out);
}

static inline void induct_view_update(reduct_t* reduct, reduct_handle_t handle, induct_widget_t* widget)
{
    /// @todo Optimize

    induct_widget_raw_t newProps;
    induct_view_parse(reduct, widget, handle, &newProps);

    if (widget->id != newProps.id || memcmp(&widget->props, &newProps.props, sizeof(induct_widget_props_t)) != 0)
    {
        induct_widget_set_id(reduct, widget, newProps.id);
        induct_widget_set_props(reduct, widget, &newProps.props);
    }

    size_t childCount = newProps.children != NULL ? newProps.children->length : 0;
    
    induct_widget_t* currentChild = widget->children;
    induct_widget_t* nextChild;
    for (size_t i = 0; i < childCount; i++)
    {
        if (currentChild == NULL)
        {
            currentChild = induct_widget_new_child(reduct, widget);
        }
        nextChild = currentChild->sibling;
        induct_view_update(reduct, newProps.children->handles[i], currentChild);
        currentChild = nextChild;
    }

    while (currentChild != NULL)
    {
        nextChild = currentChild->sibling;
        induct_widget_free(currentChild);
        currentChild = nextChild;
    }
}

void induct_view_call(reduct_t* reduct, reduct_handle_t callable, reduct_handle_t state, induct_widget_t** root)
{
    assert(reduct != NULL);
    assert(root != NULL);

    if (*root == NULL)
    {
        *root = induct_widget_new(reduct, NULL);
    }

    reduct_handle_t result = reduct_eval_call(reduct, callable, 1, &state);
    induct_view_update(reduct, result, *root);
}
