#include <induct/view.h>
#include <reduct/reduct.h>
#include <stdint.h>
#include <string.h>

typedef struct induct_widget_raw
{
    reduct_atom_t* id;
    reduct_atom_t* content;
    reduct_atom_t* display;
    reduct_atom_t* alignContent;
    reduct_atom_t* alignItems;
    reduct_atom_t* alignSelf;
    reduct_atom_t* flexDirection;
    reduct_atom_t* flexWrap;
    reduct_atom_t* justifyContent;
    reduct_atom_t* transitionEasing;
    reduct_list_t* children;
    induct_widget_props_t props;
} induct_widget_raw_t;

static inline reduct_schema_id_t induct_view_register_schema(reduct_t* reduct)
{
    static reduct_schema_t schema[] = {REDUCT_SCHEMA_FIELD("id", induct_widget_raw_t, id, ATOM),
        REDUCT_SCHEMA_FIELD("content", induct_widget_raw_t, content, ATOM),
        REDUCT_SCHEMA_FIELD("min-width", induct_widget_raw_t, props.minWidth, FLOAT),
        REDUCT_SCHEMA_FIELD("max-width", induct_widget_raw_t, props.maxWidth, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY("width", induct_widget_raw_t, props.width, FLOAT),
        REDUCT_SCHEMA_FIELD("min-height", induct_widget_raw_t, props.minHeight, FLOAT),
        REDUCT_SCHEMA_FIELD("max-height", induct_widget_raw_t, props.maxHeight, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY("height", induct_widget_raw_t, props.height, FLOAT),
        REDUCT_SCHEMA_FIELD("display", induct_widget_raw_t, display, ATOM),
        REDUCT_SCHEMA_FIELD("align-content", induct_widget_raw_t, alignContent, ATOM),
        REDUCT_SCHEMA_FIELD("align-items", induct_widget_raw_t, alignItems, ATOM),
        REDUCT_SCHEMA_FIELD("align-self", induct_widget_raw_t, alignSelf, ATOM),
        REDUCT_SCHEMA_FIELD("flex-direction", induct_widget_raw_t, flexDirection, ATOM),
        REDUCT_SCHEMA_FIELD("flex-wrap", induct_widget_raw_t, flexWrap, ATOM),
        REDUCT_SCHEMA_FIELD("justify-content", induct_widget_raw_t, justifyContent, ATOM),
        REDUCT_SCHEMA_FIELD("flex-basis", induct_widget_raw_t, props.flexBasis, FLOAT),
        REDUCT_SCHEMA_FIELD("flex-grow", induct_widget_raw_t, props.flexGrow, FLOAT),
        REDUCT_SCHEMA_FIELD("flex-shrink", induct_widget_raw_t, props.flexShrink, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY("flex", induct_widget_raw_t, props.flex, FLOAT),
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
        REDUCT_SCHEMA_FIELD("color", induct_widget_raw_t, props.color.argb, UINT),
        REDUCT_SCHEMA_FIELD("font-size", induct_widget_raw_t, props.fontSize, FLOAT),
        REDUCT_SCHEMA_FIELD("transition", induct_widget_raw_t, props.transition, FLOAT),
        REDUCT_SCHEMA_FIELD("transition-easing", induct_widget_raw_t, transitionEasing, ATOM),
        REDUCT_SCHEMA_FIELD("focusable", induct_widget_raw_t, props.focusable, BOOL),
        REDUCT_SCHEMA_FIELD("children", induct_widget_raw_t, children, LIST)};

    return reduct_schema_new(reduct, sizeof(schema) / sizeof(schema[0]), schema);
}

static inline void induct_view_parse_enums(induct_widget_t* root, induct_widget_raw_t* raw)
{
    assert(root != NULL);
    assert(raw != NULL);

    reduct_t* reduct = root->ctx->reduct;
    induct_widget_ctx_t* ctx = root->ctx;

    if (raw->display != NULL)
    {
        raw->display = reduct_atom_ensure_interned(root->ctx->reduct, raw->display);
    }
    if (raw->flexDirection != NULL)
    {
        raw->flexDirection = reduct_atom_ensure_interned(root->ctx->reduct, raw->flexDirection);
    }
    if (raw->flexWrap != NULL)
    {
        raw->flexWrap = reduct_atom_ensure_interned(root->ctx->reduct, raw->flexWrap);
    }
    if (raw->justifyContent != NULL)
    {
        raw->justifyContent = reduct_atom_ensure_interned(root->ctx->reduct, raw->justifyContent);
    }
    if (raw->alignContent != NULL)
    {
        raw->alignContent = reduct_atom_ensure_interned(root->ctx->reduct, raw->alignContent);
    }
    if (raw->alignItems != NULL)
    {
        raw->alignItems = reduct_atom_ensure_interned(root->ctx->reduct, raw->alignItems);
    }
    if (raw->alignSelf != NULL)
    {
        raw->alignSelf = reduct_atom_ensure_interned(root->ctx->reduct, raw->alignSelf);
    }

    if (raw->content != NULL)
    {
        raw->content = reduct_atom_ensure_interned(root->ctx->reduct, raw->content);
    }

    if (raw->display == ctx->none)
    {
        raw->props.display = INDUCT_DISPLAY_NONE;
    }
    else if (raw->display == ctx->flex)
    {
        raw->props.display = INDUCT_DISPLAY_FLEX;
    }
    else if (raw->display == ctx->grid)
    {
        raw->props.display = INDUCT_DISPLAY_GRID;
    }
    else if (raw->display != NULL)
    {
        REDUCT_ERROR_THROW(reduct, "induct: view: invalid value for 'display'");
    }

    if (raw->flexDirection == ctx->row)
    {
        raw->props.flexDirection = INDUCT_FLEX_DIRECTION_ROW;
    }
    else if (raw->flexDirection == ctx->rowReverse)
    {
        raw->props.flexDirection = INDUCT_FLEX_DIRECTION_ROW_REVERSE;
    }
    else if (raw->flexDirection == ctx->column)
    {
        raw->props.flexDirection = INDUCT_FLEX_DIRECTION_COLUMN;
    }
    else if (raw->flexDirection == ctx->columnReverse)
    {
        raw->props.flexDirection = INDUCT_FLEX_DIRECTION_COLUMN_REVERSE;
    }
    else if (raw->flexDirection != NULL)
    {
        REDUCT_ERROR_THROW(reduct, "induct: view: invalid value for 'flex-direction'");
    }

    if (raw->flexWrap == ctx->nowrap)
    {
        raw->props.flexWrap = INDUCT_FLEX_WRAP_NOWRAP;
    }
    else if (raw->flexWrap == ctx->wrap)
    {
        raw->props.flexWrap = INDUCT_FLEX_WRAP_WRAP;
    }
    else if (raw->flexWrap == ctx->wrapReverse)
    {
        raw->props.flexWrap = INDUCT_FLEX_WRAP_WRAP_REVERSE;
    }
    else if (raw->flexWrap != NULL)
    {
        REDUCT_ERROR_THROW(reduct, "induct: view: invalid value for 'flex-wrap'");
    }

    if (raw->justifyContent == ctx->flexStart)
    {
        raw->props.justifyContent = INDUCT_JUSTIFY_CONTENT_FLEX_START;
    }
    else if (raw->justifyContent == ctx->flexEnd)
    {
        raw->props.justifyContent = INDUCT_JUSTIFY_CONTENT_FLEX_END;
    }
    else if (raw->justifyContent == ctx->center)
    {
        raw->props.justifyContent = INDUCT_JUSTIFY_CONTENT_CENTER;
    }
    else if (raw->justifyContent == ctx->spaceBetween)
    {
        raw->props.justifyContent = INDUCT_JUSTIFY_CONTENT_SPACE_BETWEEN;
    }
    else if (raw->justifyContent == ctx->spaceAround)
    {
        raw->props.justifyContent = INDUCT_JUSTIFY_CONTENT_SPACE_AROUND;
    }
    else if (raw->justifyContent != NULL)
    {
        REDUCT_ERROR_THROW(reduct, "induct: view: invalid value for 'justify-content'");
    }

    if (raw->alignContent == ctx->flexStart)
    {
        raw->props.alignContent = INDUCT_ALIGN_CONTENT_FLEX_START;
    }
    else if (raw->alignContent == ctx->flexEnd)
    {
        raw->props.alignContent = INDUCT_ALIGN_CONTENT_FLEX_END;
    }
    else if (raw->alignContent == ctx->center)
    {
        raw->props.alignContent = INDUCT_ALIGN_CONTENT_CENTER;
    }
    else if (raw->alignContent == ctx->spaceBetween)
    {
        raw->props.alignContent = INDUCT_ALIGN_CONTENT_SPACE_BETWEEN;
    }
    else if (raw->alignContent == ctx->spaceAround)
    {
        raw->props.alignContent = INDUCT_ALIGN_CONTENT_SPACE_AROUND;
    }
    else if (raw->alignContent == ctx->stretch)
    {
        raw->props.alignContent = INDUCT_ALIGN_CONTENT_STRETCH;
    }
    else if (raw->alignContent != NULL)
    {
        REDUCT_ERROR_THROW(reduct, "induct: view: invalid value for 'align-content'");
    }

    if (raw->alignItems == ctx->flexStart)
    {
        raw->props.alignItems = INDUCT_ALIGN_ITEMS_FLEX_START;
    }
    else if (raw->alignItems == ctx->flexEnd)
    {
        raw->props.alignItems = INDUCT_ALIGN_ITEMS_FLEX_END;
    }
    else if (raw->alignItems == ctx->center)
    {
        raw->props.alignItems = INDUCT_ALIGN_ITEMS_CENTER;
    }
    else if (raw->alignItems == ctx->baseline)
    {
        raw->props.alignItems = INDUCT_ALIGN_ITEMS_BASELINE;
    }
    else if (raw->alignItems == ctx->stretch)
    {
        raw->props.alignItems = INDUCT_ALIGN_ITEMS_STRETCH;
    }
    else if (raw->alignItems != NULL)
    {
        REDUCT_ERROR_THROW(reduct, "induct: view: invalid value for 'align-items'");
    }

    if (raw->alignSelf == ctx->flexStart)
    {
        raw->props.alignSelf = INDUCT_ALIGN_SELF_FLEX_START;
    }
    else if (raw->alignSelf == ctx->flexEnd)
    {
        raw->props.alignSelf = INDUCT_ALIGN_SELF_FLEX_END;
    }
    else if (raw->alignSelf == ctx->center)
    {
        raw->props.alignSelf = INDUCT_ALIGN_SELF_CENTER;
    }
    else if (raw->alignSelf == ctx->baseline)
    {
        raw->props.alignSelf = INDUCT_ALIGN_SELF_BASELINE;
    }
    else if (raw->alignSelf == ctx->stretch)
    {
        raw->props.alignSelf = INDUCT_ALIGN_SELF_STRETCH;
    }
    else if (raw->alignSelf != NULL)
    {
        REDUCT_ERROR_THROW(reduct, "induct: view: invalid value for 'align-self'");
    }

    if (raw->transitionEasing != NULL)
    {
        raw->transitionEasing = reduct_atom_ensure_interned(reduct, raw->transitionEasing);
    }

    if (raw->transitionEasing == ctx->linear)
    {
        raw->props.transitionEasing = INDUCT_WIDGET_EASING_LINEAR;
    }
    else if (raw->transitionEasing == ctx->easeIn)
    {
        raw->props.transitionEasing = INDUCT_WIDGET_EASING_IN;
    }
    else if (raw->transitionEasing == ctx->easeOut)
    {
        raw->props.transitionEasing = INDUCT_WIDGET_EASING_OUT;
    }
    else if (raw->transitionEasing == ctx->easeInOut)
    {
        raw->props.transitionEasing = INDUCT_WIDGET_EASING_IN_OUT;
    }
    else if (raw->transitionEasing != NULL)
    {
        REDUCT_ERROR_THROW(reduct, "induct: view: invalid value for 'transition-easing'");
    }
    else if (raw->props.transition > 0.0)
    {
        raw->props.transitionEasing = INDUCT_WIDGET_EASING_IN_OUT;
    }
}

static inline void induct_view_parse(reduct_t* reduct, induct_widget_t* root, reduct_handle_t handle,
    induct_widget_raw_t* out)
{
    assert(reduct != NULL);
    assert(root != NULL);
    assert(out != NULL);

    if (!root->ctx->schemaRegistered)
    {
        root->ctx->schemaId = induct_view_register_schema(reduct);
        root->ctx->schemaRegistered = true;
    }

    memset(out, 0, sizeof(induct_widget_raw_t));

    out->props.maxWidth = DBL_MAX;
    out->props.maxHeight = DBL_MAX;
    out->props.color = INDUCT_PIXEL_WHITE;
    out->props.fontSize = 16.0;
    out->props.alignContent = INDUCT_ALIGN_CONTENT_INITIAL;
    out->props.alignItems = INDUCT_ALIGN_ITEMS_INITIAL;
    out->props.flexBasis = INDUCT_FLEX_BASIS_INITIAL;
    out->props.flexShrink = INDUCT_FLEX_SHRINK_INITIAL;

    reduct_schema_apply(reduct, root->ctx->schemaId, handle, out);

    induct_view_parse_enums(root, out);
}

static inline void induct_view_update(reduct_t* reduct, reduct_handle_t handle, induct_widget_t* widget, uint64_t now)
{

    induct_widget_raw_t newProps;
    induct_view_parse(reduct, widget, handle, &newProps);

    if (widget->id != newProps.id || widget->content != newProps.content
        || memcmp(&widget->animTarget, &newProps.props, sizeof(induct_widget_props_t)) != 0)
    {
        induct_widget_set_id(reduct, widget, newProps.id);
        induct_widget_set_content(reduct, widget, newProps.content);
        induct_widget_set_props(reduct, widget, &newProps.props, now);
        induct_widget_mark_dirty(widget, INDUCT_DIRTY_PROPS);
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
        induct_view_update(reduct, newProps.children->handles[i], currentChild, now);
        currentChild = nextChild;
    }

    if (currentChild != NULL)
    {
        induct_widget_mark_dirty(widget, INDUCT_DIRTY_STRUCTURE);
    }

    while (currentChild != NULL)
    {
        nextChild = currentChild->sibling;
        induct_widget_free(currentChild);
        currentChild = nextChild;
    }
}

static reduct_atom_t* induct_view_nearest_id(induct_widget_t* widget)
{
    for (induct_widget_t* current = widget; current != NULL; current = current->parent)
    {
        if (current->id != NULL)
        {
            return current->id;
        }
    }

    return NULL;
}

static void induct_view_condition_chain(induct_widget_t* widget, induct_widget_condition_t condition)
{
    for (induct_widget_t* current = widget; current != NULL; current = current->parent)
    {
        current->condition |= condition;
    }
}

static void induct_view_conditions_clear(induct_widget_t* widget)
{
    if (widget == NULL)
    {
        return;
    }

    widget->condition &=
        ~(INDUCT_WIDGET_CONDITION_HOVERED | INDUCT_WIDGET_CONDITION_ACTIVE | INDUCT_WIDGET_CONDITION_FOCUSED);

    for (induct_widget_t* child = widget->children; child != NULL; child = child->sibling)
    {
        induct_view_conditions_clear(child);
    }
}

void induct_view_input(reduct_t* reduct, induct_widget_t* root, const induct_window_input_t* input)
{
    REDUCT_UNUSED(reduct);

    if (root == NULL)
    {
        return;
    }

    assert(input != NULL);

    induct_widget_ctx_t* ctx = root->ctx;

    ctx->mouseX = input->mouseX;
    ctx->mouseY = input->mouseY;
    ctx->mousePressed = input->mousePressed;
    ctx->mouseInside = input->mouseInside;

    ctx->hovered = input->mouseInside ? induct_widget_hit_test(root, input->mouseX, input->mouseY) : NULL;

    if (input->mousePressed && !ctx->prevPressed)
    {
        ctx->active = ctx->hovered;

        ctx->focused = NULL;
        for (induct_widget_t* current = ctx->hovered; current != NULL; current = current->parent)
        {
            if (current->animTarget.focusable)
            {
                ctx->focused = current;
                break;
            }
        }
    }
    else if (!input->mousePressed && ctx->prevPressed)
    {
        ctx->active = NULL;
    }

    ctx->prevPressed = input->mousePressed;

    induct_view_conditions_clear(root);
    if (ctx->hovered != NULL)
    {
        induct_view_condition_chain(ctx->hovered, INDUCT_WIDGET_CONDITION_HOVERED);
    }
    if (ctx->active != NULL)
    {
        induct_view_condition_chain(ctx->active, INDUCT_WIDGET_CONDITION_ACTIVE);
    }
    if (ctx->focused != NULL)
    {
        induct_view_condition_chain(ctx->focused, INDUCT_WIDGET_CONDITION_FOCUSED);
    }
}

static reduct_handle_t induct_view_ui_state(reduct_t* reduct, induct_widget_ctx_t* ctx)
{
    reduct_atom_t* hoverId = induct_view_nearest_id(ctx->hovered);
    reduct_atom_t* activeId = induct_view_nearest_id(ctx->active);
    reduct_atom_t* focusId = induct_view_nearest_id(ctx->focused);

    return REDUCT_HANDLE_CREATE_ALIST(reduct, 6, "ui-hover-id",
        (hoverId != NULL) ? REDUCT_HANDLE_FROM_ATOM(hoverId) : REDUCT_HANDLE_NIL(reduct), "ui-active-id",
        (activeId != NULL) ? REDUCT_HANDLE_FROM_ATOM(activeId) : REDUCT_HANDLE_NIL(reduct), "ui-focus-id",
        (focusId != NULL) ? REDUCT_HANDLE_FROM_ATOM(focusId) : REDUCT_HANDLE_NIL(reduct), "ui-mouse-x",
        REDUCT_HANDLE_FROM_NUMBER(ctx->mouseX), "ui-mouse-y", REDUCT_HANDLE_FROM_NUMBER(ctx->mouseY),
        "ui-mouse-pressed", REDUCT_HANDLE_FROM_BOOL(reduct, ctx->mousePressed));
}

void induct_view_call(reduct_t* reduct, reduct_handle_t callable, reduct_handle_t state, uint64_t now,
    induct_widget_t** root)
{
    assert(reduct != NULL);
    assert(root != NULL);

    if (*root == NULL)
    {
        *root = induct_widget_new(reduct, NULL);
    }

    reduct_handle_t uiState = induct_view_ui_state(reduct, (*root)->ctx);

    reduct_handle_t input = uiState;
    if (REDUCT_HANDLE_IS_LIST(state))
    {
        reduct_handle_t argv[2] = {state, uiState};
        input = reduct_merge(reduct, 2, argv);
    }

    reduct_handle_t result = reduct_eval_call(reduct, callable, 1, &input);
    induct_view_update(reduct, result, *root, now);
}
