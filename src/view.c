#include <induct/view.h>
#include <math.h>
#include <reduct/reduct.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct induct_widget_raw
{
    reduct_atom_t* id;
    reduct_atom_t* content;
    reduct_atom_t* display;
    reduct_atom_t* overflow;
    reduct_atom_t* visible;
    reduct_atom_t* hidden;
    reduct_atom_t* alignContent;
    reduct_atom_t* alignItems;
    reduct_atom_t* alignSelf;
    reduct_atom_t* flexDirection;
    reduct_atom_t* flexWrap;
    reduct_atom_t* justifyContent;
    reduct_atom_t* transitionEasing;
    reduct_list_t* children;
    induct_widget_handlers_t handlers;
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
        REDUCT_SCHEMA_FIELD("overflow", induct_widget_raw_t, overflow, ATOM),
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
        REDUCT_SCHEMA_FIELD("on-click", induct_widget_raw_t, handlers.onClick, HANDLE),
        REDUCT_SCHEMA_FIELD("on-press", induct_widget_raw_t, handlers.onPress, HANDLE),
        REDUCT_SCHEMA_FIELD("on-release", induct_widget_raw_t, handlers.onRelease, HANDLE),
        REDUCT_SCHEMA_FIELD("on-drag", induct_widget_raw_t, handlers.onDrag, HANDLE),
        REDUCT_SCHEMA_FIELD("on-enter", induct_widget_raw_t, handlers.onEnter, HANDLE),
        REDUCT_SCHEMA_FIELD("on-leave", induct_widget_raw_t, handlers.onLeave, HANDLE),
        REDUCT_SCHEMA_FIELD("on-focus", induct_widget_raw_t, handlers.onFocus, HANDLE),
        REDUCT_SCHEMA_FIELD("on-blur", induct_widget_raw_t, handlers.onBlur, HANDLE),
        REDUCT_SCHEMA_FIELD("on-key-down", induct_widget_raw_t, handlers.onKeyDown, HANDLE),
        REDUCT_SCHEMA_FIELD("on-key-up", induct_widget_raw_t, handlers.onKeyUp, HANDLE),
        REDUCT_SCHEMA_FIELD("children", induct_widget_raw_t, children, LIST)};

    return reduct_schema_new(reduct, sizeof(schema) / sizeof(schema[0]), schema);
}

static inline void induct_view_validate_handlers(reduct_t* reduct, induct_widget_raw_t* raw)
{
#define INDUCT_VIEW_VALIDATE_HANDLER(_field, _name) \
    do \
    { \
        REDUCT_ERROR_ASSERT(reduct, \
            REDUCT_HANDLE_IS_NIL(raw->_field) || REDUCT_HANDLE_IS_CALLABLE(reduct, raw->_field), \
            "induct: view: '" _name "' must be callable"); \
    } while (0)

    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onClick, "on-click");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onPress, "on-press");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onRelease, "on-release");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onDrag, "on-drag");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onEnter, "on-enter");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onLeave, "on-leave");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onFocus, "on-focus");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onBlur, "on-blur");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onKeyDown, "on-key-down");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onKeyUp, "on-key-up");

#undef INDUCT_VIEW_VALIDATE_HANDLER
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

    if (raw->overflow == ctx->visible)
    {
        raw->props.overflow = INDUCT_OVERFLOW_VISIBLE;
    }
    else if (raw->overflow == ctx->hidden)
    {
        raw->props.overflow = INDUCT_OVERFLOW_HIDDEN;
    }
    else if (raw->overflow != NULL)
    {
        REDUCT_ERROR_THROW(reduct, "induct: view: invalid value for 'overflow'");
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
    out->handlers.onClick = REDUCT_HANDLE_NIL(reduct);
    out->handlers.onPress = out->handlers.onClick;
    out->handlers.onRelease = out->handlers.onClick;
    out->handlers.onDrag = out->handlers.onClick;
    out->handlers.onEnter = out->handlers.onClick;
    out->handlers.onLeave = out->handlers.onClick;
    out->handlers.onFocus = out->handlers.onClick;
    out->handlers.onBlur = out->handlers.onClick;
    out->handlers.onKeyDown = out->handlers.onClick;
    out->handlers.onKeyUp = out->handlers.onClick;

    reduct_schema_apply(reduct, root->ctx->schemaId, handle, out);

    induct_view_validate_handlers(reduct, out);
    induct_view_parse_enums(root, out);
}

static inline void induct_view_update(reduct_t* reduct, reduct_handle_t handle, induct_widget_t* widget, uint64_t now)
{
    induct_widget_raw_t raw;
    induct_view_parse(reduct, widget, handle, &raw);

    if (widget->id != raw.id || widget->content != raw.content ||
        memcmp(&widget->animTarget, &raw.props, sizeof(induct_widget_props_t)) != 0)
    {
        induct_widget_set_id(widget, raw.id);
        induct_widget_set_content(widget, raw.content);
        induct_widget_set_props(widget, &raw.props, now);
        induct_widget_mark_dirty(widget, INDUCT_DIRTY_PROPS);
    }

    induct_widget_set_handlers(widget, &raw.handlers);

    size_t childCount = raw.children != NULL ? raw.children->length : 0;

    induct_widget_t* currentChild = widget->children;
    induct_widget_t* nextChild;
    for (size_t i = 0; i < childCount; i++)
    {
        if (currentChild == NULL)
        {
            currentChild = induct_widget_new_child(reduct, widget);
        }
        nextChild = currentChild->sibling;
        induct_view_update(reduct, raw.children->handles[i], currentChild, now);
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

void induct_view_conditions_update(induct_widget_t* root)
{
    if (root == NULL)
    {
        return;
    }

    induct_widget_ctx_t* ctx = root->ctx;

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

    induct_view_conditions_update(root);
}

static reduct_handle_t induct_view_ui_state_ctx(reduct_t* reduct, induct_widget_ctx_t* ctx)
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

reduct_handle_t induct_view_ui_state(reduct_t* reduct, induct_widget_t* root)
{
    if (root == NULL)
    {
        return REDUCT_HANDLE_NIL(reduct);
    }

    return induct_view_ui_state_ctx(reduct, root->ctx);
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

    reduct_handle_t uiState = induct_view_ui_state_ctx(reduct, (*root)->ctx);

    reduct_handle_t input = uiState;
    if (REDUCT_HANDLE_IS_LIST(state))
    {
        reduct_handle_t argv[2] = {state, uiState};
        input = reduct_merge(reduct, 2, argv);
    }

    reduct_handle_t result = reduct_eval_call(reduct, callable, 1, &input);

    if (!REDUCT_HANDLE_IS_NIL((*root)->ctx->lastModel))
    {
        REDUCT_HANDLE_RELEASE(reduct, (*root)->ctx->lastModel);
    }
    (*root)->ctx->lastModel = result;
    REDUCT_HANDLE_RETAIN(reduct, (*root)->ctx->lastModel);

    induct_view_update(reduct, result, *root, now);
}

#define INDUCT_VIEW_CLICK_TIME 400000000ULL

#define INDUCT_VIEW_CLICK_SLOP 5.0

static reduct_handle_t induct_view_find_handler(reduct_t* reduct, induct_widget_t* widget, size_t offset)
{
    for (induct_widget_t* current = widget; current != NULL; current = current->parent)
    {
        reduct_handle_t handler = *(const reduct_handle_t*)((const char*)&current->handlers + offset);
        if (!REDUCT_HANDLE_IS_NIL(handler))
        {
            return handler;
        }
    }

    return REDUCT_HANDLE_NIL(reduct);
}

static bool induct_view_is_within(const induct_widget_t* widget, const induct_widget_t* ancestor)
{
    for (const induct_widget_t* current = widget; current != NULL; current = current->parent)
    {
        if (current == ancestor)
        {
            return true;
        }
    }

    return false;
}

static reduct_handle_t induct_view_invoke(reduct_t* reduct, induct_widget_t* root, reduct_handle_t handler,
    reduct_handle_t state, reduct_handle_t payload)
{
    reduct_handle_t uiState = induct_view_ui_state(reduct, root);

    reduct_handle_t input = uiState;
    if (REDUCT_HANDLE_IS_LIST(state))
    {
        reduct_handle_t argv[3] = {state, uiState, payload};
        input = reduct_merge(reduct, 3, argv);
    }
    else
    {
        reduct_handle_t argv[2] = {uiState, payload};
        input = reduct_merge(reduct, 2, argv);
    }

    reduct_handle_t result = reduct_eval_call(reduct, handler, 1, &input);

    return result;
}

static reduct_handle_t induct_view_dispatch_handler(reduct_t* reduct, induct_widget_t* root, reduct_handle_t handler,
    reduct_handle_t state, reduct_handle_t payload)
{
    reduct_handle_t next = induct_view_invoke(reduct, root, handler, state, payload);

    REDUCT_HANDLE_RETAIN(reduct, next);
    REDUCT_HANDLE_RELEASE(reduct, state);

    return next;
}

static reduct_handle_t induct_view_button_payload(reduct_t* reduct, uint32_t button)
{
    return REDUCT_HANDLE_CREATE_ALIST(reduct, 1, "ui-button", REDUCT_HANDLE_FROM_NUMBER((double)button));
}

static reduct_handle_t induct_view_click_payload(reduct_t* reduct, uint32_t button, uint32_t clickCount)
{
    return REDUCT_HANDLE_CREATE_ALIST(reduct, 2, "ui-button", REDUCT_HANDLE_FROM_NUMBER((double)button),
        "ui-click-count", REDUCT_HANDLE_FROM_NUMBER((double)clickCount));
}

static reduct_handle_t induct_view_empty_payload(reduct_t* reduct)
{
    return REDUCT_HANDLE_CREATE_LIST(reduct, 0);
}

static reduct_handle_t induct_view_key_payload(reduct_t* reduct, const induct_window_event_t* event)
{
    reduct_handle_t text = REDUCT_HANDLE_NIL(reduct);
    if (event->key.textLength > 0)
    {
        text = REDUCT_HANDLE_CREATE_STRING(reduct, event->key.text);
    }

    return REDUCT_HANDLE_CREATE_ALIST(reduct, 3, "ui-key", REDUCT_HANDLE_FROM_NUMBER((double)event->key.key), "ui-text",
        text, "ui-modifiers", REDUCT_HANDLE_FROM_NUMBER((double)event->key.modifiers));
}

static size_t induct_view_collect_focusable(induct_widget_t* widget, induct_widget_t** out, size_t* count)
{
    size_t total = 0;

    if (widget->animTarget.focusable)
    {
        if (out != NULL)
        {
            out[*count] = widget;
        }
        (*count)++;
        total++;
    }

    for (induct_widget_t* child = widget->children; child != NULL; child = child->sibling)
    {
        total += induct_view_collect_focusable(child, out, count);
    }

    return total;
}

static induct_widget_t* induct_view_next_focusable(induct_widget_t* root, induct_widget_t* current, bool reverse)
{
    size_t count = 0;
    size_t total = induct_view_collect_focusable(root, NULL, &count);
    if (total == 0)
    {
        return NULL;
    }

    induct_widget_t** focusables = malloc(total * sizeof(induct_widget_t*));
    if (focusables == NULL)
    {
        return NULL;
    }

    count = 0;
    induct_view_collect_focusable(root, focusables, &count);

    induct_widget_t* next = NULL;
    if (current == NULL)
    {
        next = reverse ? focusables[total - 1] : focusables[0];
    }
    else
    {
        for (size_t i = 0; i < total; i++)
        {
            if (focusables[i] == current)
            {
                next = reverse ? focusables[(i + total - 1) % total] : focusables[(i + 1) % total];
                break;
            }
        }
    }

    free(focusables);
    return next;
}

static bool induct_view_scroll(induct_widget_t* root, double x, double y, double delta)
{
    induct_widget_t* target = induct_widget_hit_test(root, x, y);
    if (target == NULL)
    {
        return false;
    }

    for (induct_widget_t* current = target; current != NULL; current = current->parent)
    {
        if (current->animTarget.overflow != INDUCT_OVERFLOW_HIDDEN)
        {
            continue;
        }

        // The content extent is relative to the content box, the scrollable range is the amount by which
        // the content exceeds the viewport of the content box.
        double viewport = INDUCT_RECT_HEIGHT(current->layout) - current->animTarget.borderWidthTop -
            current->animTarget.borderWidthBottom - current->animTarget.paddingTop - current->animTarget.paddingBottom;
        double range = current->contentHeight - viewport;
        if (range <= 0.0)
        {
            continue;
        }

        double offset = REDUCT_CLAMP(current->scrollY + delta, 0.0, range);
        if (offset != current->scrollY)
        {
            current->scrollY = offset;
            induct_widget_mark_dirty(current, INDUCT_DIRTY_RENDER);
            return true;
        }

        return false;
    }

    return false;
}

reduct_handle_t induct_view_dispatch(reduct_t* reduct, induct_widget_t* root, const induct_window_event_t* events,
    size_t count, reduct_handle_t state, uint64_t now)
{
    assert(reduct != NULL);

    if (root == NULL)
    {
        return state;
    }

    induct_widget_ctx_t* ctx = root->ctx;
    bool changed = false;

    for (size_t i = 0; i < count; i++)
    {
        const induct_window_event_t* event = &events[i];

        switch (event->type)
        {
        case INDUCT_WINDOW_EVENT_MOTION:
        {
            ctx->mouseX = event->motion.x;
            ctx->mouseY = event->motion.y;

            if (ctx->active == NULL)
            {
                break;
            }

            reduct_handle_t handler =
                induct_view_find_handler(reduct, ctx->active, offsetof(induct_widget_handlers_t, onDrag));
            if (!REDUCT_HANDLE_IS_NIL(handler))
            {
                reduct_handle_t payload = induct_view_button_payload(reduct, ctx->activeButton);
                state = induct_view_dispatch_handler(reduct, root, handler, state, payload);
            }
            break;
        }
        case INDUCT_WINDOW_EVENT_BUTTON:
        {
            ctx->mouseX = event->button.x;
            ctx->mouseY = event->button.y;

            induct_widget_t* target = induct_widget_hit_test(root, event->button.x, event->button.y);

            if (event->button.pressed)
            {
                printf("PRESS: target=%p\n", (void*)target);
                ctx->active = target;
                ctx->activeButton = event->button.button;

                if (event->button.button == 1)
                {
                    induct_widget_t* focus = NULL;
                    for (induct_widget_t* current = target; current != NULL; current = current->parent)
                    {
                        if (current->animTarget.focusable)
                        {
                            focus = current;
                            break;
                        }
                    }

                    if (focus != ctx->focused)
                    {
                        if (ctx->focused != NULL)
                        {
                            reduct_handle_t blur = induct_view_find_handler(reduct, ctx->focused,
                                offsetof(induct_widget_handlers_t, onBlur));
                            if (!REDUCT_HANDLE_IS_NIL(blur))
                            {
                                state = induct_view_dispatch_handler(reduct, root, blur, state,
                                    induct_view_empty_payload(reduct));
                            }
                        }

                        ctx->focused = focus;

                        if (focus != NULL)
                        {
                            reduct_handle_t focusHandler =
                                induct_view_find_handler(reduct, focus, offsetof(induct_widget_handlers_t, onFocus));
                            if (!REDUCT_HANDLE_IS_NIL(focusHandler))
                            {
                                state = induct_view_dispatch_handler(reduct, root, focusHandler, state,
                                    induct_view_empty_payload(reduct));
                            }
                        }

                        changed = true;
                    }

                    if (ctx->clickCount != 0 && target == ctx->lastClickTarget &&
                        now - ctx->lastClickTime <= INDUCT_VIEW_CLICK_TIME &&
                        fabs(event->button.x - ctx->lastClickX) <= INDUCT_VIEW_CLICK_SLOP &&
                        fabs(event->button.y - ctx->lastClickY) <= INDUCT_VIEW_CLICK_SLOP)
                    {
                        ctx->clickCount++;
                    }
                    else
                    {
                        ctx->clickCount = 1;
                    }

                    ctx->lastClickTime = now;
                    ctx->lastClickX = event->button.x;
                    ctx->lastClickY = event->button.y;
                    ctx->lastClickTarget = target;
                }

                reduct_handle_t press =
                    induct_view_find_handler(reduct, target, offsetof(induct_widget_handlers_t, onPress));
                if (!REDUCT_HANDLE_IS_NIL(press))
                {
                    reduct_handle_t payload = event->button.button == 1
                        ? induct_view_click_payload(reduct, event->button.button, ctx->clickCount)
                        : induct_view_button_payload(reduct, event->button.button);
                    state = induct_view_dispatch_handler(reduct, root, press, state, payload);
                }

                changed = true;
            }
            else
            {
                reduct_handle_t release =
                    induct_view_find_handler(reduct, target, offsetof(induct_widget_handlers_t, onRelease));
                if (!REDUCT_HANDLE_IS_NIL(release))
                {
                    reduct_handle_t payload = induct_view_button_payload(reduct, event->button.button);
                    state = induct_view_dispatch_handler(reduct, root, release, state, payload);
                }

                if (event->button.button == 1 && ctx->active != NULL && induct_view_is_within(target, ctx->active))
                {
                    reduct_handle_t click =
                        induct_view_find_handler(reduct, ctx->active, offsetof(induct_widget_handlers_t, onClick));
                    printf("CLICK: active=%p within=%d clickNil=%d\n", (void*)ctx->active,
                        (int)induct_view_is_within(target, ctx->active), (int)REDUCT_HANDLE_IS_NIL(click));
                    if (!REDUCT_HANDLE_IS_NIL(click))
                    {
                        reduct_handle_t payload =
                            induct_view_click_payload(reduct, event->button.button, ctx->clickCount);
                        state = induct_view_dispatch_handler(reduct, root, click, state, payload);
                    }
                }

                ctx->active = NULL;
                changed = true;
            }
            break;
        }
        case INDUCT_WINDOW_EVENT_KEY:
        {
            if (ctx->focused == NULL)
            {
                break;
            }

            size_t keyOffset = event->key.pressed ? offsetof(induct_widget_handlers_t, onKeyDown)
                                                  : offsetof(induct_widget_handlers_t, onKeyUp);
            reduct_handle_t keyHandler = induct_view_find_handler(reduct, ctx->focused, keyOffset);
            if (!REDUCT_HANDLE_IS_NIL(keyHandler))
            {
                state = induct_view_dispatch_handler(reduct, root, keyHandler, state,
                    induct_view_key_payload(reduct, event));
                changed = true;
                break;
            }

            if (event->key.key == INDUCT_KEY_TAB && !event->key.pressed)
            {
                induct_widget_t* next = induct_view_next_focusable(root, ctx->focused,
                    (event->key.modifiers & INDUCT_WINDOW_MODIFIER_SHIFT) != 0);
                if (next != NULL && next != ctx->focused)
                {
                    reduct_handle_t blur =
                        induct_view_find_handler(reduct, ctx->focused, offsetof(induct_widget_handlers_t, onBlur));
                    if (!REDUCT_HANDLE_IS_NIL(blur))
                    {
                        state =
                            induct_view_dispatch_handler(reduct, root, blur, state, induct_view_empty_payload(reduct));
                    }

                    ctx->focused = next;

                    reduct_handle_t focusHandler =
                        induct_view_find_handler(reduct, next, offsetof(induct_widget_handlers_t, onFocus));
                    if (!REDUCT_HANDLE_IS_NIL(focusHandler))
                    {
                        state = induct_view_dispatch_handler(reduct, root, focusHandler, state,
                            induct_view_empty_payload(reduct));
                    }

                    changed = true;
                }
            }
            break;
        }
        case INDUCT_WINDOW_EVENT_WHEEL:
        {
            if (induct_view_scroll(root, event->wheel.x, event->wheel.y, event->wheel.z * 50.0))
            {
                changed = true;
            }
            break;
        }
        case INDUCT_WINDOW_EVENT_ENTER:
        case INDUCT_WINDOW_EVENT_LEAVE:
        case INDUCT_WINDOW_EVENT_NONE:
        default:
            break;
        }
    }

    if (ctx->hovered != ctx->prevHovered)
    {
        if (ctx->prevHovered != NULL)
        {
            reduct_handle_t leave =
                induct_view_find_handler(reduct, ctx->prevHovered, offsetof(induct_widget_handlers_t, onLeave));
            if (!REDUCT_HANDLE_IS_NIL(leave))
            {
                state = induct_view_dispatch_handler(reduct, root, leave, state, induct_view_empty_payload(reduct));
            }
        }

        if (ctx->hovered != NULL)
        {
            reduct_handle_t enter =
                induct_view_find_handler(reduct, ctx->hovered, offsetof(induct_widget_handlers_t, onEnter));
            if (!REDUCT_HANDLE_IS_NIL(enter))
            {
                state = induct_view_dispatch_handler(reduct, root, enter, state, induct_view_empty_payload(reduct));
            }
        }

        ctx->prevHovered = ctx->hovered;
        changed = true;
    }

    if (changed)
    {
        induct_view_conditions_update(root);
    }

    return state;
}

#ifdef INDUCT_TESTING

#include "test.h"

static reduct_handle_t induct_test_view_lookup(reduct_t* reduct, reduct_handle_t alist, const char* key)
{
    if (!REDUCT_HANDLE_IS_LIST(alist))
    {
        return REDUCT_HANDLE_NIL(reduct);
    }

    reduct_list_t* list = REDUCT_HANDLE_TO_LIST(alist);
    for (size_t i = 0; i < list->length; i++)
    {
        reduct_handle_t pair = list->handles[i];
        if (!REDUCT_HANDLE_IS_LIST(pair))
        {
            continue;
        }

        reduct_list_t* entries = REDUCT_HANDLE_TO_LIST(pair);
        if (entries->length != 2)
        {
            continue;
        }

        reduct_atom_t* entryKey = REDUCT_HANDLE_TO_ATOM(entries->handles[0]);
        if (reduct_atom_is_equal(entryKey, key, strlen(key)))
        {
            return entries->handles[1];
        }
    }

    return REDUCT_HANDLE_NIL(reduct);
}

static reduct_handle_t inductTestViewModel;
static int inductTestViewHandlerCalls = 0;
static reduct_handle_t inductTestViewHandlerResult;

static reduct_handle_t induct_test_view_callable(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    (void)reduct;
    (void)argc;
    (void)argv;
    return inductTestViewModel;
}

static reduct_handle_t induct_test_view_handler(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    (void)reduct;
    (void)argc;
    (void)argv;
    inductTestViewHandlerCalls++;
    return inductTestViewHandlerResult;
}

static reduct_handle_t induct_test_view_alist(reduct_t* reduct, ...)
{
    va_list args;
    va_start(args, reduct);

    size_t count = 0;
    va_list countArgs;
    va_copy(countArgs, args);
    while (va_arg(countArgs, const char*) != NULL)
    {
        (void)va_arg(countArgs, reduct_handle_t);
        count++;
    }
    va_end(countArgs);

    reduct_list_entry_t* entries = malloc(count * sizeof(reduct_list_entry_t));
    for (size_t i = 0; i < count; i++)
    {
        entries[i].key = va_arg(args, const char*);
        entries[i].value = va_arg(args, reduct_handle_t);
    }
    va_end(args);

    reduct_handle_t alist = REDUCT_HANDLE_FROM_LIST(reduct_list_new_alist_entries(reduct, count, entries));
    free(entries);
    return alist;
}

INDUCT_TEST_DEFINE(view_call_builds_tree)
{
    reduct_t* reduct = inductTestReduct;

    reduct_handle_t childModel = induct_test_view_alist(reduct, "id", REDUCT_HANDLE_CREATE_STRING(reduct, "btn"),
        "flex-basis", REDUCT_HANDLE_CREATE_NUMBER(reduct, 50.0), NULL);
    reduct_handle_t children = REDUCT_HANDLE_FROM_LIST(reduct_list_new_handles(reduct, 1, &childModel));
    inductTestViewModel = induct_test_view_alist(reduct, "flex-direction",
        REDUCT_HANDLE_CREATE_STRING(reduct, "column"), "children", children, NULL);
    REDUCT_HANDLE_RETAIN(reduct, inductTestViewModel);

    induct_widget_t* root = NULL;
    induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable), REDUCT_HANDLE_NIL(reduct),
        0, &root);

    INDUCT_TEST_ASSERT(root != NULL);
    INDUCT_TEST_ASSERT(root->children != NULL);
    INDUCT_TEST_ASSERT(root->children->sibling == NULL);
    INDUCT_TEST_ASSERT_NEAR(root->animTarget.flexDirection, INDUCT_FLEX_DIRECTION_COLUMN, 0.000001);

    induct_widget_t* child = root->children;
    INDUCT_TEST_ASSERT(child->id != NULL);
    INDUCT_TEST_ASSERT(reduct_atom_is_equal(child->id, "btn", 3));
    INDUCT_TEST_ASSERT_NEAR(child->animTarget.flexBasis, 50.0, 0.000001);

    REDUCT_HANDLE_RELEASE(reduct, inductTestViewModel);
    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_call_updates_tree)
{
    reduct_t* reduct = inductTestReduct;

    reduct_handle_t firstModel = induct_test_view_alist(reduct, "id", REDUCT_HANDLE_CREATE_STRING(reduct, "a"), NULL);
    reduct_handle_t secondModel = induct_test_view_alist(reduct, "id", REDUCT_HANDLE_CREATE_STRING(reduct, "b"), NULL);
    reduct_handle_t children =
        REDUCT_HANDLE_FROM_LIST(reduct_list_new_handles(reduct, 2, (reduct_handle_t[]){firstModel, secondModel}));
    inductTestViewModel = induct_test_view_alist(reduct, "children", children, NULL);
    REDUCT_HANDLE_RETAIN(reduct, inductTestViewModel);

    induct_widget_t* root = NULL;
    induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable), REDUCT_HANDLE_NIL(reduct),
        0, &root);
    induct_widget_t* first = root->children;
    induct_widget_t* second = first->sibling;
    INDUCT_TEST_ASSERT(first != NULL && second != NULL);

    induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable), REDUCT_HANDLE_NIL(reduct),
        0, &root);
    INDUCT_TEST_ASSERT(root->children == first);
    INDUCT_TEST_ASSERT(root->children->sibling == second);

    children = REDUCT_HANDLE_FROM_LIST(reduct_list_new_handles(reduct, 1, &firstModel));
    REDUCT_HANDLE_RELEASE(reduct, inductTestViewModel);
    inductTestViewModel = induct_test_view_alist(reduct, "children", children, NULL);
    REDUCT_HANDLE_RETAIN(reduct, inductTestViewModel);

    induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable), REDUCT_HANDLE_NIL(reduct),
        0, &root);
    INDUCT_TEST_ASSERT(root->children == first);
    INDUCT_TEST_ASSERT(first->sibling == NULL);
    INDUCT_TEST_ASSERT(root->childrenTail == first);

    REDUCT_HANDLE_RELEASE(reduct, inductTestViewModel);
    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_call_invalid_enum)
{
    reduct_t* reduct = inductTestReduct;

    inductTestViewModel = induct_test_view_alist(reduct, "display", REDUCT_HANDLE_CREATE_STRING(reduct, "bogus"), NULL);
    REDUCT_HANDLE_RETAIN(reduct, inductTestViewModel);

    induct_widget_t* root = NULL;
    reduct_error_t error = REDUCT_ERROR();
    REDUCT_ERROR_TRY(reduct, &error)
    {
        induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable),
            REDUCT_HANDLE_NIL(reduct), 0, &root);
    }

    INDUCT_TEST_ASSERT(!REDUCT_ERROR_SUCCESS(&error));

    REDUCT_HANDLE_RELEASE(reduct, inductTestViewModel);
    if (root != NULL)
    {
        induct_widget_free(root);
    }
}

INDUCT_TEST_DEFINE(view_input_ui_state)
{
    reduct_t* reduct = inductTestReduct;

    induct_widget_t* root = induct_widget_new(reduct, NULL);
    induct_widget_t* child = induct_widget_new(reduct, root);
    reduct_atom_t* id = reduct_atom_lookup(reduct, "panel", 5, REDUCT_ATOM_LOOKUP_NONE);
    induct_widget_set_id(child, id);

    root->layout = INDUCT_RECT(0, 0, 200, 100);
    child->layout = INDUCT_RECT(0, 0, 50, 100);

    induct_window_input_t input = {.mouseX = 25.0, .mouseY = 50.0, .mousePressed = true, .mouseInside = true};
    induct_view_input(reduct, root, &input);

    INDUCT_TEST_ASSERT(root->ctx->hovered == child);
    INDUCT_TEST_ASSERT((child->condition & INDUCT_WIDGET_CONDITION_HOVERED) != 0);
    INDUCT_TEST_ASSERT((root->condition & INDUCT_WIDGET_CONDITION_HOVERED) != 0);

    reduct_handle_t uiState = induct_view_ui_state(reduct, root);
    INDUCT_TEST_ASSERT_NEAR(reduct_handle_as_number(reduct, induct_test_view_lookup(reduct, uiState, "ui-mouse-x")),
        25.0, 0.000001);
    INDUCT_TEST_ASSERT(REDUCT_HANDLE_IS_NUMBER(REDUCT_HANDLE_FROM_BOOL(reduct, true))
            ? reduct_handle_as_number(reduct, induct_test_view_lookup(reduct, uiState, "ui-mouse-pressed")) == 1.0
            : false);

    reduct_handle_t hoverId = induct_test_view_lookup(reduct, uiState, "ui-hover-id");
    INDUCT_TEST_ASSERT(!REDUCT_HANDLE_IS_NIL(hoverId));
    INDUCT_TEST_ASSERT(REDUCT_HANDLE_TO_ATOM(hoverId) == id);

    input.mouseInside = false;
    input.mousePressed = false;
    induct_view_input(reduct, root, &input);
    INDUCT_TEST_ASSERT(root->ctx->hovered == NULL);
    INDUCT_TEST_ASSERT((child->condition & INDUCT_WIDGET_CONDITION_HOVERED) == 0);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_dispatch_click)
{
    reduct_t* reduct = inductTestReduct;

    induct_widget_t* root = induct_widget_new(reduct, NULL);
    induct_widget_t* child = induct_widget_new(reduct, root);
    root->layout = INDUCT_RECT(0, 0, 200, 100);
    child->layout = INDUCT_RECT(0, 0, 50, 100);

    induct_widget_handlers_t handlers = {0};
    handlers.onClick = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    handlers.onPress = REDUCT_HANDLE_NIL(reduct);
    handlers.onRelease = REDUCT_HANDLE_NIL(reduct);
    handlers.onDrag = REDUCT_HANDLE_NIL(reduct);
    handlers.onEnter = REDUCT_HANDLE_NIL(reduct);
    handlers.onLeave = REDUCT_HANDLE_NIL(reduct);
    handlers.onFocus = REDUCT_HANDLE_NIL(reduct);
    handlers.onBlur = REDUCT_HANDLE_NIL(reduct);
    handlers.onKeyDown = REDUCT_HANDLE_NIL(reduct);
    handlers.onKeyUp = REDUCT_HANDLE_NIL(reduct);
    induct_widget_set_handlers(child, &handlers);

    inductTestViewHandlerCalls = 0;
    inductTestViewHandlerResult = REDUCT_HANDLE_CREATE_NUMBER(reduct, 42.0);

    induct_window_event_t events[2] = {0};
    events[0].type = INDUCT_WINDOW_EVENT_BUTTON;
    events[0].button.x = 25.0;
    events[0].button.y = 50.0;
    events[0].button.pressed = true;
    events[0].button.button = 1;
    events[1].type = INDUCT_WINDOW_EVENT_BUTTON;
    events[1].button.x = 25.0;
    events[1].button.y = 50.0;
    events[1].button.pressed = false;
    events[1].button.button = 1;

    reduct_handle_t state = induct_view_dispatch(reduct, root, events, 2, REDUCT_HANDLE_NIL(reduct), 1000000000);

    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 1);
    INDUCT_TEST_ASSERT_NEAR(reduct_handle_as_number(reduct, state), 42.0, 0.000001);
    INDUCT_TEST_ASSERT(root->ctx->active == NULL);

    inductTestViewHandlerCalls = 0;
    events[0].button.pressed = true;
    events[1].button.x = 150.0;
    events[1].button.y = 50.0;
    state = induct_view_dispatch(reduct, root, events, 2, REDUCT_HANDLE_NIL(reduct), 2000000000);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 0);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_dispatch_hover_and_focus)
{
    reduct_t* reduct = inductTestReduct;

    induct_widget_t* root = induct_widget_new(reduct, NULL);
    induct_widget_t* child = induct_widget_new(reduct, root);
    root->layout = INDUCT_RECT(0, 0, 200, 100);
    child->layout = INDUCT_RECT(0, 0, 50, 100);
    child->animTarget.focusable = true;

    induct_widget_handlers_t handlers = {0};
    handlers.onEnter = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    handlers.onLeave = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    handlers.onFocus = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    handlers.onBlur = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    handlers.onClick = REDUCT_HANDLE_NIL(reduct);
    handlers.onPress = REDUCT_HANDLE_NIL(reduct);
    handlers.onRelease = REDUCT_HANDLE_NIL(reduct);
    handlers.onDrag = REDUCT_HANDLE_NIL(reduct);
    handlers.onKeyDown = REDUCT_HANDLE_NIL(reduct);
    handlers.onKeyUp = REDUCT_HANDLE_NIL(reduct);
    induct_widget_set_handlers(child, &handlers);

    inductTestViewHandlerCalls = 0;

    induct_window_input_t input = {.mouseX = 25.0, .mouseY = 50.0, .mousePressed = false, .mouseInside = true};
    induct_view_input(reduct, root, &input);
    induct_view_dispatch(reduct, root, NULL, 0, REDUCT_HANDLE_NIL(reduct), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 1);

    induct_window_event_t press = {.type = INDUCT_WINDOW_EVENT_BUTTON};
    press.button.x = 25.0;
    press.button.y = 50.0;
    press.button.pressed = true;
    press.button.button = 1;
    induct_view_dispatch(reduct, root, &press, 1, REDUCT_HANDLE_NIL(reduct), 0);
    INDUCT_TEST_ASSERT(root->ctx->focused == child);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 2);

    induct_window_event_t pressOutside = {.type = INDUCT_WINDOW_EVENT_BUTTON};
    pressOutside.button.x = 150.0;
    pressOutside.button.y = 50.0;
    pressOutside.button.pressed = true;
    pressOutside.button.button = 1;
    induct_view_dispatch(reduct, root, &pressOutside, 1, REDUCT_HANDLE_NIL(reduct), 0);
    INDUCT_TEST_ASSERT(root->ctx->focused == NULL);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 3);

    input.mouseX = 150.0;
    induct_view_input(reduct, root, &input);
    induct_view_dispatch(reduct, root, NULL, 0, REDUCT_HANDLE_NIL(reduct), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 4);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_dispatch_key_and_tab)
{
    reduct_t* reduct = inductTestReduct;

    induct_widget_t* root = induct_widget_new(reduct, NULL);
    induct_widget_t* first = induct_widget_new(reduct, root);
    induct_widget_t* second = induct_widget_new(reduct, root);
    first->animTarget.focusable = true;
    second->animTarget.focusable = true;

    induct_widget_handlers_t handlers = {0};
    handlers.onKeyDown = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    handlers.onKeyUp = REDUCT_HANDLE_NIL(reduct);
    handlers.onClick = REDUCT_HANDLE_NIL(reduct);
    handlers.onPress = REDUCT_HANDLE_NIL(reduct);
    handlers.onRelease = REDUCT_HANDLE_NIL(reduct);
    handlers.onDrag = REDUCT_HANDLE_NIL(reduct);
    handlers.onEnter = REDUCT_HANDLE_NIL(reduct);
    handlers.onLeave = REDUCT_HANDLE_NIL(reduct);
    handlers.onFocus = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    handlers.onBlur = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    induct_widget_set_handlers(first, &handlers);
    induct_widget_set_handlers(second, &handlers);

    inductTestViewHandlerCalls = 0;

    induct_window_event_t key = {0};
    key.type = INDUCT_WINDOW_EVENT_KEY;
    key.key.key = (induct_key_t)'a';
    key.key.pressed = true;
    key.key.text[0] = 'a';
    key.key.textLength = 1;
    induct_view_dispatch(reduct, root, &key, 1, REDUCT_HANDLE_NIL(reduct), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 0);

    root->ctx->focused = first;
    induct_view_dispatch(reduct, root, &key, 1, REDUCT_HANDLE_NIL(reduct), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 1);

    induct_window_event_t tab = {0};
    tab.type = INDUCT_WINDOW_EVENT_KEY;
    tab.key.key = INDUCT_KEY_TAB;
    tab.key.pressed = false;
    induct_view_dispatch(reduct, root, &tab, 1, REDUCT_HANDLE_NIL(reduct), 0);
    INDUCT_TEST_ASSERT(root->ctx->focused == second);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 3);

    tab.key.modifiers = INDUCT_WINDOW_MODIFIER_SHIFT;
    induct_view_dispatch(reduct, root, &tab, 1, REDUCT_HANDLE_NIL(reduct), 0);
    INDUCT_TEST_ASSERT(root->ctx->focused == first);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_dispatch_wheel_scroll)
{
    reduct_t* reduct = inductTestReduct;

    induct_widget_t* root = induct_widget_new(reduct, NULL);
    induct_widget_t* container = induct_widget_new(reduct, root);
    induct_widget_t* child = induct_widget_new(reduct, container);

    root->layout = INDUCT_RECT(0, 0, 200, 100);
    container->layout = INDUCT_RECT(0, 0, 200, 100);
    container->animTarget.overflow = INDUCT_OVERFLOW_HIDDEN;
    container->contentHeight = 300.0;
    child->layout = INDUCT_RECT(0, 0, 200, 300);

    induct_window_event_t wheel = {0};
    wheel.type = INDUCT_WINDOW_EVENT_WHEEL;
    wheel.wheel.x = 100.0;
    wheel.wheel.y = 50.0;
    wheel.wheel.z = 1.0;

    induct_view_dispatch(reduct, root, &wheel, 1, REDUCT_HANDLE_NIL(reduct), 0);
    INDUCT_TEST_ASSERT_NEAR(container->scrollY, 50.0, 0.000001);

    for (int i = 0; i < 10; i++)
    {
        induct_view_dispatch(reduct, root, &wheel, 1, REDUCT_HANDLE_NIL(reduct), 0);
    }
    INDUCT_TEST_ASSERT_NEAR(container->scrollY, 200.0, 0.000001);

    wheel.wheel.z = -1.0;
    for (int i = 0; i < 10; i++)
    {
        induct_view_dispatch(reduct, root, &wheel, 1, REDUCT_HANDLE_NIL(reduct), 0);
    }
    INDUCT_TEST_ASSERT_NEAR(container->scrollY, 0.0, 0.000001);

    container->contentHeight = 50.0;
    induct_view_dispatch(reduct, root, &wheel, 1, REDUCT_HANDLE_NIL(reduct), 0);
    INDUCT_TEST_ASSERT_NEAR(container->scrollY, 0.0, 0.000001);

    induct_widget_free(root);
}

#endif
