#include <induct/view.h>
#include <math.h>
#include <reduct/reduct.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct induct_widget_raw
{
    reduct_string_t* id;
    reduct_string_t* content;
    reduct_string_t* font;
    reduct_string_t* image;
    reduct_string_t* cursorImage;
    reduct_list_t* children;
    induct_widget_handlers_t handlers;
    induct_widget_painter_t painter;
    induct_widget_props_t props;
} induct_widget_raw_t;

static const reduct_schema_enum_t inductViewDisplayEntries[] = {
    {"none", INDUCT_DISPLAY_NONE},
    {"flex", INDUCT_DISPLAY_FLEX},
    {"grid", INDUCT_DISPLAY_GRID},
};

static const reduct_schema_enum_t inductViewOverflowEntries[] = {
    {"visible", INDUCT_OVERFLOW_VISIBLE},
    {"hidden", INDUCT_OVERFLOW_HIDDEN},
};

static const reduct_schema_enum_t inductViewFlexDirectionEntries[] = {
    {"row", INDUCT_FLEX_DIRECTION_ROW},
    {"row-reverse", INDUCT_FLEX_DIRECTION_ROW_REVERSE},
    {"column", INDUCT_FLEX_DIRECTION_COLUMN},
    {"column-reverse", INDUCT_FLEX_DIRECTION_COLUMN_REVERSE},
};

static const reduct_schema_enum_t inductViewFlexWrapEntries[] = {
    {"nowrap", INDUCT_FLEX_WRAP_NOWRAP},
    {"wrap", INDUCT_FLEX_WRAP_WRAP},
    {"wrap-reverse", INDUCT_FLEX_WRAP_WRAP_REVERSE},
};

static const reduct_schema_enum_t inductViewJustifyContentEntries[] = {
    {"flex-start", INDUCT_JUSTIFY_CONTENT_FLEX_START},
    {"flex-end", INDUCT_JUSTIFY_CONTENT_FLEX_END},
    {"center", INDUCT_JUSTIFY_CONTENT_CENTER},
    {"space-between", INDUCT_JUSTIFY_CONTENT_SPACE_BETWEEN},
    {"space-around", INDUCT_JUSTIFY_CONTENT_SPACE_AROUND},
};

static const reduct_schema_enum_t inductViewAlignContentEntries[] = {
    {"flex-start", INDUCT_ALIGN_CONTENT_FLEX_START},
    {"flex-end", INDUCT_ALIGN_CONTENT_FLEX_END},
    {"center", INDUCT_ALIGN_CONTENT_CENTER},
    {"space-between", INDUCT_ALIGN_CONTENT_SPACE_BETWEEN},
    {"space-around", INDUCT_ALIGN_CONTENT_SPACE_AROUND},
    {"stretch", INDUCT_ALIGN_CONTENT_STRETCH},
};

static const reduct_schema_enum_t inductViewAlignItemsEntries[] = {
    {"flex-start", INDUCT_ALIGN_ITEMS_FLEX_START},
    {"flex-end", INDUCT_ALIGN_ITEMS_FLEX_END},
    {"center", INDUCT_ALIGN_ITEMS_CENTER},
    {"baseline", INDUCT_ALIGN_ITEMS_BASELINE},
    {"stretch", INDUCT_ALIGN_ITEMS_STRETCH},
};

static const reduct_schema_enum_t inductViewAlignSelfEntries[] = {
    {"flex-start", INDUCT_ALIGN_SELF_FLEX_START},
    {"flex-end", INDUCT_ALIGN_SELF_FLEX_END},
    {"center", INDUCT_ALIGN_SELF_CENTER},
    {"baseline", INDUCT_ALIGN_SELF_BASELINE},
    {"stretch", INDUCT_ALIGN_SELF_STRETCH},
};

static const reduct_schema_enum_t inductViewCursorEntries[] = {
    {"inherit", INDUCT_CURSOR_INHERIT},
    {"auto", INDUCT_CURSOR_AUTO},
    {"default", INDUCT_CURSOR_DEFAULT},
    {"none", INDUCT_CURSOR_NONE},
    {"context-menu", INDUCT_CURSOR_CONTEXT_MENU},
    {"help", INDUCT_CURSOR_HELP},
    {"pointer", INDUCT_CURSOR_POINTER},
    {"progress", INDUCT_CURSOR_PROGRESS},
    {"wait", INDUCT_CURSOR_WAIT},
    {"cell", INDUCT_CURSOR_CELL},
    {"crosshair", INDUCT_CURSOR_CROSSHAIR},
    {"text", INDUCT_CURSOR_TEXT},
    {"vertical-text", INDUCT_CURSOR_VERTICAL_TEXT},
    {"alias", INDUCT_CURSOR_ALIAS},
    {"copy", INDUCT_CURSOR_COPY},
    {"move", INDUCT_CURSOR_MOVE},
    {"no-drop", INDUCT_CURSOR_NO_DROP},
    {"not-allowed", INDUCT_CURSOR_NOT_ALLOWED},
    {"grab", INDUCT_CURSOR_GRAB},
    {"grabbing", INDUCT_CURSOR_GRABBING},
    {"e-resize", INDUCT_CURSOR_E_RESIZE},
    {"n-resize", INDUCT_CURSOR_N_RESIZE},
    {"ne-resize", INDUCT_CURSOR_NE_RESIZE},
    {"nw-resize", INDUCT_CURSOR_NW_RESIZE},
    {"s-resize", INDUCT_CURSOR_S_RESIZE},
    {"se-resize", INDUCT_CURSOR_SE_RESIZE},
    {"sw-resize", INDUCT_CURSOR_SW_RESIZE},
    {"w-resize", INDUCT_CURSOR_W_RESIZE},
    {"ew-resize", INDUCT_CURSOR_EW_RESIZE},
    {"ns-resize", INDUCT_CURSOR_NS_RESIZE},
    {"nesw-resize", INDUCT_CURSOR_NESW_RESIZE},
    {"nwse-resize", INDUCT_CURSOR_NWSE_RESIZE},
    {"col-resize", INDUCT_CURSOR_COL_RESIZE},
    {"row-resize", INDUCT_CURSOR_ROW_RESIZE},
    {"all-scroll", INDUCT_CURSOR_ALL_SCROLL},
    {"zoom-in", INDUCT_CURSOR_ZOOM_IN},
    {"zoom-out", INDUCT_CURSOR_ZOOM_OUT},
};

static const reduct_schema_enum_t inductViewImageFitEntries[] = {
    {"fill", INDUCT_IMAGE_FIT_FILL},
    {"contain", INDUCT_IMAGE_FIT_CONTAIN},
    {"cover", INDUCT_IMAGE_FIT_COVER},
    {"none", INDUCT_IMAGE_FIT_NONE},
};

static const reduct_schema_enum_t inductViewTransitionEasingEntries[] = {
    {"linear", INDUCT_WIDGET_EASING_LINEAR},
    {"ease-in", INDUCT_WIDGET_EASING_IN},
    {"ease-out", INDUCT_WIDGET_EASING_OUT},
    {"ease-in-out", INDUCT_WIDGET_EASING_IN_OUT},
};

static inline reduct_schema_id_t induct_view_register_schema(reduct_t* reduct)
{
    static reduct_schema_t schema[] = {
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "id", id, STRING),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "content", content, STRING),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "font", font, STRING),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "image", image, STRING),
        REDUCT_SCHEMA_FIELD_ENUM(induct_widget_raw_t, "cursor", props.cursor, inductViewCursorEntries),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "cursor-image", cursorImage, STRING),
        REDUCT_SCHEMA_FIELD_ARRAY(induct_widget_raw_t, "cursor-hotspot", props.cursorHotspot, FLOAT),
        REDUCT_SCHEMA_FIELD_ENUM(induct_widget_raw_t, "image-fit", props.imageFit, inductViewImageFitEntries),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "image-tint", props.imageTint.argb, UINT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "min-width", props.minWidth, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "max-width", props.maxWidth, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY(induct_widget_raw_t, "width", props.width, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "min-height", props.minHeight, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "max-height", props.maxHeight, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY(induct_widget_raw_t, "height", props.height, FLOAT),
        REDUCT_SCHEMA_FIELD_ENUM(induct_widget_raw_t, "display", props.display, inductViewDisplayEntries),
        REDUCT_SCHEMA_FIELD_ENUM(induct_widget_raw_t, "overflow", props.overflow, inductViewOverflowEntries),
        REDUCT_SCHEMA_FIELD_ENUM(induct_widget_raw_t, "align-content", props.alignContent,
            inductViewAlignContentEntries),
        REDUCT_SCHEMA_FIELD_ENUM(induct_widget_raw_t, "align-items", props.alignItems, inductViewAlignItemsEntries),
        REDUCT_SCHEMA_FIELD_ENUM(induct_widget_raw_t, "align-self", props.alignSelf, inductViewAlignSelfEntries),
        REDUCT_SCHEMA_FIELD_ENUM(induct_widget_raw_t, "flex-direction", props.flexDirection,
            inductViewFlexDirectionEntries),
        REDUCT_SCHEMA_FIELD_ENUM(induct_widget_raw_t, "flex-wrap", props.flexWrap, inductViewFlexWrapEntries),
        REDUCT_SCHEMA_FIELD_ENUM(induct_widget_raw_t, "justify-content", props.justifyContent,
            inductViewJustifyContentEntries),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "flex-basis", props.flexBasis, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "flex-grow", props.flexGrow, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "flex-shrink", props.flexShrink, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY(induct_widget_raw_t, "flex", props.flex, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "row-gap", props.rowGap, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "column-gap", props.columnGap, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY(induct_widget_raw_t, "gap", props.gap, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "margin-left", props.marginLeft, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "margin-top", props.marginTop, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "margin-right", props.marginRight, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "margin-bottom", props.marginBottom, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY_BROADCAST(induct_widget_raw_t, "margin", props.margin, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "padding-left", props.paddingLeft, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "padding-top", props.paddingTop, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "padding-right", props.paddingRight, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "padding-bottom", props.paddingBottom, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY_BROADCAST(induct_widget_raw_t, "padding", props.padding, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "border-color-left", props.borderColorLeft, INT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "border-color-top", props.borderColorTop, INT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "border-color-right", props.borderColorRight, INT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "border-color-bottom", props.borderColorBottom, INT),
        REDUCT_SCHEMA_FIELD_ARRAY_BROADCAST(induct_widget_raw_t, "border-color", props.borderColor, INT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "border-radius-top-left", props.borderRadiusTopLeft, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "border-radius-top-right", props.borderRadiusTopRight, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "border-radius-bottom-right", props.borderRadiusBottomRight, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "border-radius-bottom-left", props.borderRadiusBottomLeft, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY_BROADCAST(induct_widget_raw_t, "border-radius", props.borderRadius, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "border-width-left", props.borderWidthLeft, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "border-width-top", props.borderWidthTop, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "border-width-right", props.borderWidthRight, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "border-width-bottom", props.borderWidthBottom, FLOAT),
        REDUCT_SCHEMA_FIELD_ARRAY_BROADCAST(induct_widget_raw_t, "border-width", props.borderWidth, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "background", props.background.argb, UINT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "color", props.color.argb, UINT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "font-size", props.fontSize, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "font-weight", props.fontWeight, FLOAT),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "transition", props.transition, FLOAT),
        REDUCT_SCHEMA_FIELD_ENUM(induct_widget_raw_t, "transition-easing", props.transitionEasing,
            inductViewTransitionEasingEntries),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "focusable", props.focusable, BOOL),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "on-click", handlers.onClick, HANDLE),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "on-activate", handlers.onActivate, HANDLE),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "on-submit", handlers.onSubmit, HANDLE),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "on-press", handlers.onPress, HANDLE),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "on-release", handlers.onRelease, HANDLE),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "on-drag", handlers.onDrag, HANDLE),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "on-enter", handlers.onEnter, HANDLE),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "on-leave", handlers.onLeave, HANDLE),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "on-focus", handlers.onFocus, HANDLE),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "on-blur", handlers.onBlur, HANDLE),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "on-key-down", handlers.onKeyDown, HANDLE),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "on-key-up", handlers.onKeyUp, HANDLE),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "on-text-input", handlers.onTextInput, HANDLE),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "paint", painter.function, HANDLE),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "paint-args", painter.args, HANDLE),
        REDUCT_SCHEMA_FIELD(induct_widget_raw_t, "children", children, LIST),
    };

    return REDUCT_SCHEMA_NEW(reduct, schema);
}

static inline void induct_view_validate_handlers(reduct_t* reduct, reduct_handle_t handle, induct_widget_raw_t* raw)
{
#define INDUCT_VIEW_VALIDATE_HANDLER(_field, _name) \
    do \
    { \
        if (!REDUCT_HANDLE_IS_NONE(raw->_field) && !REDUCT_HANDLE_IS_CALLABLE(raw->_field)) \
        { \
            REDUCT_ERROR_THROW_AT(reduct, handle, "induct: view: '" _name "' must be callable"); \
        } \
    } while (0)

    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onClick, "on-click");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onActivate, "on-activate");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onSubmit, "on-submit");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onPress, "on-press");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onRelease, "on-release");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onDrag, "on-drag");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onEnter, "on-enter");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onLeave, "on-leave");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onFocus, "on-focus");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onBlur, "on-blur");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onKeyDown, "on-key-down");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onKeyUp, "on-key-up");
    INDUCT_VIEW_VALIDATE_HANDLER(handlers.onTextInput, "on-text-input");

#undef INDUCT_VIEW_VALIDATE_HANDLER
}

static inline void induct_view_validate_painter(reduct_t* reduct, reduct_handle_t handle, induct_widget_raw_t* raw)
{
    if (!REDUCT_HANDLE_IS_NONE(raw->painter.function) && !REDUCT_HANDLE_IS_NATIVE(raw->painter.function))
    {
        REDUCT_ERROR_THROW_AT(reduct, handle, "induct: view: 'paint' must be a native");
    }
}

#define INDUCT_VIEW_EASING_UNSET ((induct_widget_easing_t) - 1)

static inline void induct_view_intern(reduct_t* reduct, reduct_string_t** value)
{
    if (*value != NULL)
    {
        *value = reduct_string_ensure_interned(reduct, *value);
    }
}

static inline void induct_view_finalize(induct_widget_t* root, induct_widget_raw_t* raw)
{
    assert(root != NULL);
    assert(raw != NULL);

    reduct_t* reduct = root->ctx->reduct;

    induct_view_intern(reduct, &raw->id);
    induct_view_intern(reduct, &raw->content);
    induct_view_intern(reduct, &raw->font);
    induct_view_intern(reduct, &raw->image);
    induct_view_intern(reduct, &raw->cursorImage);

    if (raw->props.transitionEasing == INDUCT_VIEW_EASING_UNSET)
    {
        raw->props.transitionEasing =
            raw->props.transition > 0.0 ? INDUCT_WIDGET_EASING_IN_OUT : INDUCT_WIDGET_EASING_LINEAR;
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

    induct_widget_props_init(&out->props);
    out->props.transitionEasing = INDUCT_VIEW_EASING_UNSET;
    induct_widget_handlers_clear(&out->handlers);
    induct_widget_painter_clear(&out->painter);

    reduct_schema_apply(reduct, root->ctx->schemaId, handle,
        REDUCT_SCHEMA_APPLY_STRICT_KEYS | REDUCT_SCHEMA_APPLY_STRICT_VALUES, out);

    induct_view_validate_handlers(reduct, handle, out);
    induct_view_validate_painter(reduct, handle, out);
    induct_view_finalize(root, out);
}

static inline void induct_view_update(reduct_t* reduct, reduct_handle_t handle, induct_widget_t* widget, uint64_t now)
{
    induct_widget_raw_t raw;
    induct_view_parse(reduct, widget, handle, &raw);

    if (widget->id != raw.id || widget->content != raw.content || widget->font != raw.font ||
        widget->image != raw.image || memcmp(&widget->animTarget, &raw.props, sizeof(induct_widget_props_t)) != 0)
    {
        induct_widget_set_id(widget, raw.id);
        induct_widget_set_content(widget, raw.content);
        induct_widget_set_font(widget, raw.font);
        induct_widget_set_image(widget, raw.image);
        induct_widget_set_cursor_image(widget, raw.cursorImage);
        induct_widget_set_props(widget, &raw.props, now);
        induct_widget_mark_dirty(widget, INDUCT_DIRTY_PROPS);
    }

    induct_widget_set_handlers(widget, &raw.handlers);
    induct_widget_set_painter(widget, &raw.painter);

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

static reduct_string_t* induct_view_nearest_id(induct_widget_t* widget)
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

induct_cursor_t induct_view_cursor(induct_widget_t* root)
{
    induct_cursor_t cursor = INDUCT_CURSOR_DEFAULT;

    if (root == NULL || root->ctx == NULL)
    {
        return cursor;
    }

    for (induct_widget_t* widget = root->ctx->hovered; widget != NULL; widget = widget->parent)
    {
        const bool hasImage = widget->cursorImage != NULL;
        if (!hasImage && widget->animTarget.cursor == INDUCT_CURSOR_INHERIT)
        {
            continue;
        }

        cursor =
            widget->animTarget.cursor == INDUCT_CURSOR_INHERIT ? INDUCT_CURSOR_DEFAULT : widget->animTarget.cursor;
        break;
    }

    return cursor;
}

static reduct_handle_t induct_view_ui_state_ctx(reduct_t* reduct, induct_widget_ctx_t* ctx)
{
    reduct_string_t* hoverId = induct_view_nearest_id(ctx->hovered);
    reduct_string_t* activeId = induct_view_nearest_id(ctx->active);
    reduct_string_t* focusId = induct_view_nearest_id(ctx->focused);

    return REDUCT_HANDLE_CREATE_ALIST(reduct, 6, "ui-hover-id",
        (hoverId != NULL) ? REDUCT_HANDLE_FROM_STRING(hoverId) : REDUCT_HANDLE_NONE(), "ui-active-id",
        (activeId != NULL) ? REDUCT_HANDLE_FROM_STRING(activeId) : REDUCT_HANDLE_NONE(), "ui-focus-id",
        (focusId != NULL) ? REDUCT_HANDLE_FROM_STRING(focusId) : REDUCT_HANDLE_NONE(), "ui-mouse-x",
        REDUCT_HANDLE_FROM_NUMBER(ctx->mouseX), "ui-mouse-y", REDUCT_HANDLE_FROM_NUMBER(ctx->mouseY),
        "ui-mouse-pressed", REDUCT_HANDLE_FROM_BOOL(ctx->mousePressed));
}

reduct_handle_t induct_view_ui_state(reduct_t* reduct, induct_widget_t* root)
{
    if (root == NULL)
    {
        return REDUCT_HANDLE_NONE();
    }

    return induct_view_ui_state_ctx(reduct, root->ctx);
}

bool induct_view_call(reduct_t* reduct, reduct_handle_t callable, reduct_handle_t state, uint64_t now,
    induct_widget_t** root)
{
    assert(reduct != NULL);
    assert(root != NULL);

    if (*root == NULL)
    {
        *root = induct_widget_new(reduct, NULL);
    }

    reduct_error_t error = REDUCT_ERROR();

    REDUCT_ERROR_TRY(reduct, &error)
    {
        reduct_handle_t uiState = induct_view_ui_state_ctx(reduct, (*root)->ctx);

        reduct_handle_t input = uiState;
        if (REDUCT_HANDLE_IS_LIST(state))
        {
            reduct_handle_t lists[2] = {state, uiState};
            input = reduct_list_merge(reduct, 2, lists);
        }

        reduct_handle_t result = reduct_eval_call(reduct, callable, 1, &input);

        if (!REDUCT_HANDLE_IS_NONE((*root)->ctx->lastModel))
        {
            REDUCT_HANDLE_RELEASE(reduct, (*root)->ctx->lastModel);
        }
        (*root)->ctx->lastModel = result;
        REDUCT_HANDLE_RETAIN(reduct, (*root)->ctx->lastModel);

        induct_view_update(reduct, result, *root, now);
    }

    if (!REDUCT_ERROR_SUCCESS(&error))
    {
        fprintf(stderr, "induct: view: skipping the frame\n");
        reduct_error_print(&error, stderr);

        return false;
    }

    return true;
}

#define INDUCT_VIEW_CLICK_TIME 400000000ULL

#define INDUCT_VIEW_CLICK_SLOP 5.0

static reduct_handle_t induct_view_find_handler(induct_widget_t* widget, size_t offset)
{
    for (induct_widget_t* current = widget; current != NULL; current = current->parent)
    {
        reduct_handle_t handler = *(const reduct_handle_t*)((const char*)&current->handlers + offset);
        if (!REDUCT_HANDLE_IS_NONE(handler))
        {
            return handler;
        }
    }

    return REDUCT_HANDLE_NONE();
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
        reduct_handle_t lists[3] = {state, uiState, payload};
        input = reduct_list_merge(reduct, 3, lists);
    }
    else
    {
        reduct_handle_t lists[2] = {uiState, payload};
        input = reduct_list_merge(reduct, 2, lists);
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
    return REDUCT_HANDLE_CREATE_ALIST(reduct, 3, "ui-key", REDUCT_HANDLE_FROM_NUMBER((double)event->key.key), "ui-modifiers",
        REDUCT_HANDLE_FROM_NUMBER((double)event->key.modifiers), "ui-text", REDUCT_HANDLE_NONE());
}

static reduct_handle_t induct_view_text_payload(reduct_t* reduct, const char* text, size_t length)
{
    reduct_string_t* string =
        reduct_string_lookup(reduct, text, length, REDUCT_STRING_LOOKUP_QUOTED | REDUCT_STRING_LOOKUP_DECODED);
    return REDUCT_HANDLE_CREATE_ALIST(reduct, 3, "ui-text", REDUCT_HANDLE_FROM_STRING(string), "ui-key",
        REDUCT_HANDLE_NONE(), "ui-modifiers", REDUCT_HANDLE_FROM_NUMBER(0.0));
}

static void induct_view_collect_focusable(induct_widget_t* widget, induct_widget_t** out, size_t* count)
{
    if (widget->animTarget.focusable)
    {
        if (out != NULL)
        {
            out[*count] = widget;
        }
        (*count)++;
    }

    for (induct_widget_t* child = widget->children; child != NULL; child = child->sibling)
    {
        induct_view_collect_focusable(child, out, count);
    }
}

static induct_widget_t* induct_view_next_focusable(induct_widget_t* root, induct_widget_t* current, bool reverse)
{
    size_t total = 0;
    induct_view_collect_focusable(root, NULL, &total);
    if (total == 0)
    {
        return NULL;
    }

    induct_widget_t** focusables = malloc(total * sizeof(induct_widget_t*));
    if (focusables == NULL)
    {
        return NULL;
    }

    size_t count = 0;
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

        const induct_rect_t content = induct_widget_content_rect(&current->animTarget, current->layout);
        double viewport = INDUCT_RECT_HEIGHT(content);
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

            reduct_handle_t handler = induct_view_find_handler(ctx->active, offsetof(induct_widget_handlers_t, onDrag));
            if (!REDUCT_HANDLE_IS_NONE(handler))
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
                            reduct_handle_t blur =
                                induct_view_find_handler(ctx->focused, offsetof(induct_widget_handlers_t, onBlur));
                            if (!REDUCT_HANDLE_IS_NONE(blur))
                            {
                                state = induct_view_dispatch_handler(reduct, root, blur, state,
                                    induct_view_empty_payload(reduct));
                            }
                        }

                        ctx->focused = focus;

                        if (focus != NULL)
                        {
                            reduct_handle_t focusHandler =
                                induct_view_find_handler(focus, offsetof(induct_widget_handlers_t, onFocus));
                            if (!REDUCT_HANDLE_IS_NONE(focusHandler))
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

                reduct_handle_t press = induct_view_find_handler(target, offsetof(induct_widget_handlers_t, onPress));
                if (!REDUCT_HANDLE_IS_NONE(press))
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
                    induct_view_find_handler(target, offsetof(induct_widget_handlers_t, onRelease));
                if (!REDUCT_HANDLE_IS_NONE(release))
                {
                    reduct_handle_t payload = induct_view_button_payload(reduct, event->button.button);
                    state = induct_view_dispatch_handler(reduct, root, release, state, payload);
                }

                if (event->button.button == 1 && ctx->active != NULL && induct_view_is_within(target, ctx->active))
                {
                    reduct_handle_t click =
                        induct_view_find_handler(ctx->active, offsetof(induct_widget_handlers_t, onActivate));
                    if (REDUCT_HANDLE_IS_NONE(click))
                    {
                        click = induct_view_find_handler(ctx->active, offsetof(induct_widget_handlers_t, onClick));
                    }
                    if (!REDUCT_HANDLE_IS_NONE(click))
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

            if (event->key.key == INDUCT_KEY_TAB && !event->key.pressed)
            {
                induct_widget_t* next = induct_view_next_focusable(root, ctx->focused,
                    (event->key.modifiers & INDUCT_WINDOW_MODIFIER_SHIFT) != 0);
                if (next != NULL && next != ctx->focused)
                {
                    reduct_handle_t blur =
                        induct_view_find_handler(ctx->focused, offsetof(induct_widget_handlers_t, onBlur));
                    if (!REDUCT_HANDLE_IS_NONE(blur))
                    {
                        state =
                            induct_view_dispatch_handler(reduct, root, blur, state, induct_view_empty_payload(reduct));
                    }

                    ctx->focused = next;

                    reduct_handle_t focusHandler =
                        induct_view_find_handler(next, offsetof(induct_widget_handlers_t, onFocus));
                    if (!REDUCT_HANDLE_IS_NONE(focusHandler))
                    {
                        state = induct_view_dispatch_handler(reduct, root, focusHandler, state,
                            induct_view_empty_payload(reduct));
                    }

                    changed = true;
                }
                break;
            }

            size_t keyOffset = event->key.pressed ? offsetof(induct_widget_handlers_t, onKeyDown)
                                                  : offsetof(induct_widget_handlers_t, onKeyUp);
            reduct_handle_t keyHandler = induct_view_find_handler(ctx->focused, keyOffset);
            if (!REDUCT_HANDLE_IS_NONE(keyHandler))
            {
                state = induct_view_dispatch_handler(reduct, root, keyHandler, state,
                    induct_view_key_payload(reduct, event));
                changed = true;
                break;
            }

            bool hasKeyHandlers = !REDUCT_HANDLE_IS_NONE(induct_view_find_handler(ctx->focused,
                                      offsetof(induct_widget_handlers_t, onKeyDown))) ||
                !REDUCT_HANDLE_IS_NONE(
                    induct_view_find_handler(ctx->focused, offsetof(induct_widget_handlers_t, onKeyUp)));
            if (hasKeyHandlers)
            {
                break;
            }

            if (event->key.pressed)
            {
                if (event->key.key == INDUCT_KEY_ENTER)
                {
                    reduct_handle_t submit =
                        induct_view_find_handler(ctx->focused, offsetof(induct_widget_handlers_t, onSubmit));
                    if (!REDUCT_HANDLE_IS_NONE(submit))
                    {
                        state = induct_view_dispatch_handler(reduct, root, submit, state,
                            induct_view_empty_payload(reduct));
                        changed = true;
                    }
                    else
                    {
                        reduct_handle_t activate =
                            induct_view_find_handler(ctx->focused, offsetof(induct_widget_handlers_t, onActivate));
                        if (!REDUCT_HANDLE_IS_NONE(activate))
                        {
                            state = induct_view_dispatch_handler(reduct, root, activate, state,
                                induct_view_empty_payload(reduct));
                            changed = true;
                        }
                    }
                }
                break;
            }

            if (event->key.key == INDUCT_KEY_SPACE)
            {
                reduct_handle_t activate =
                    induct_view_find_handler(ctx->focused, offsetof(induct_widget_handlers_t, onActivate));
                if (!REDUCT_HANDLE_IS_NONE(activate))
                {
                    state =
                        induct_view_dispatch_handler(reduct, root, activate, state, induct_view_empty_payload(reduct));
                    changed = true;
                }
            }
            break;
        }
        case INDUCT_WINDOW_EVENT_TEXT:
        {
            if (ctx->focused == NULL)
            {
                break;
            }

            reduct_handle_t handler =
                induct_view_find_handler(ctx->focused, offsetof(induct_widget_handlers_t, onTextInput));
            if (!REDUCT_HANDLE_IS_NONE(handler))
            {
                state = induct_view_dispatch_handler(reduct, root, handler, state,
                    induct_view_text_payload(reduct, event->text.text, event->text.textLength));
                changed = true;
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
                induct_view_find_handler(ctx->prevHovered, offsetof(induct_widget_handlers_t, onLeave));
            if (!REDUCT_HANDLE_IS_NONE(leave))
            {
                state = induct_view_dispatch_handler(reduct, root, leave, state, induct_view_empty_payload(reduct));
            }
        }

        if (ctx->hovered != NULL)
        {
            reduct_handle_t enter = induct_view_find_handler(ctx->hovered, offsetof(induct_widget_handlers_t, onEnter));
            if (!REDUCT_HANDLE_IS_NONE(enter))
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

static reduct_handle_t induct_test_view_lookup(reduct_handle_t alist, const char* key)
{
    if (!REDUCT_HANDLE_IS_LIST(alist))
    {
        return REDUCT_HANDLE_NONE();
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

        reduct_string_t* entryKey = REDUCT_HANDLE_TO_STRING(entries->handles[0]);
        if (reduct_string_is_equal(entryKey, key, strlen(key)))
        {
            return entries->handles[1];
        }
    }

    return REDUCT_HANDLE_NONE();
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

static reduct_handle_t induct_test_view_throw(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    (void)argc;
    (void)argv;
    REDUCT_ERROR_THROW(reduct, "induct test: the view threw");
    return REDUCT_HANDLE_NONE();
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
        "flex-basis", REDUCT_HANDLE_FROM_NUMBER(50.0), NULL);
    reduct_handle_t children = REDUCT_HANDLE_FROM_LIST(reduct_list_new_handles(reduct, 1, &childModel));
    inductTestViewModel = induct_test_view_alist(reduct, "flex-direction",
        REDUCT_HANDLE_CREATE_STRING(reduct, "column"), "children", children, NULL);
    REDUCT_HANDLE_RETAIN(reduct, inductTestViewModel);

    induct_widget_t* root = NULL;
    induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable), REDUCT_HANDLE_NONE(), 0,
        &root);

    INDUCT_TEST_ASSERT(root != NULL);
    INDUCT_TEST_ASSERT(root->children != NULL);
    INDUCT_TEST_ASSERT(root->children->sibling == NULL);
    INDUCT_TEST_ASSERT_NEAR(root->animTarget.flexDirection, INDUCT_FLEX_DIRECTION_COLUMN, 0.000001);

    induct_widget_t* child = root->children;
    INDUCT_TEST_ASSERT(child->id != NULL);
    INDUCT_TEST_ASSERT(reduct_string_is_equal(child->id, "btn", 3));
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
    induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable), REDUCT_HANDLE_NONE(), 0,
        &root);
    induct_widget_t* first = root->children;
    induct_widget_t* second = first->sibling;
    INDUCT_TEST_ASSERT(first != NULL && second != NULL);

    induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable), REDUCT_HANDLE_NONE(), 0,
        &root);
    INDUCT_TEST_ASSERT(root->children == first);
    INDUCT_TEST_ASSERT(root->children->sibling == second);

    children = REDUCT_HANDLE_FROM_LIST(reduct_list_new_handles(reduct, 1, &firstModel));
    REDUCT_HANDLE_RELEASE(reduct, inductTestViewModel);
    inductTestViewModel = induct_test_view_alist(reduct, "children", children, NULL);
    REDUCT_HANDLE_RETAIN(reduct, inductTestViewModel);

    induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable), REDUCT_HANDLE_NONE(), 0,
        &root);
    INDUCT_TEST_ASSERT(root->children == first);
    INDUCT_TEST_ASSERT(first->sibling == NULL);
    INDUCT_TEST_ASSERT(root->childrenTail == first);

    REDUCT_HANDLE_RELEASE(reduct, inductTestViewModel);
    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_call_invalid_model)
{
    reduct_t* reduct = inductTestReduct;

    inductTestViewModel = induct_test_view_alist(reduct, "display", REDUCT_HANDLE_CREATE_STRING(reduct, "bogus"), NULL);
    REDUCT_HANDLE_RETAIN(reduct, inductTestViewModel);

    induct_widget_t* root = NULL;
    volatile bool failed = false;
    reduct_error_t error = REDUCT_ERROR();
    REDUCT_ERROR_TRY(reduct, &error)
    {
        failed = !induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable),
            REDUCT_HANDLE_NONE(), 0, &root);
    }

    INDUCT_TEST_ASSERT(REDUCT_ERROR_SUCCESS(&error));
    INDUCT_TEST_ASSERT(failed);
    INDUCT_TEST_ASSERT(root->children == NULL);

    REDUCT_HANDLE_RELEASE(reduct, inductTestViewModel);
    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_call_error_skips_frame)
{
    reduct_t* reduct = inductTestReduct;

    reduct_handle_t childModel =
        induct_test_view_alist(reduct, "id", REDUCT_HANDLE_CREATE_STRING(reduct, "child"), NULL);
    reduct_handle_t children = REDUCT_HANDLE_FROM_LIST(reduct_list_new_handles(reduct, 1, &childModel));
    inductTestViewModel = induct_test_view_alist(reduct, "children", children, NULL);
    REDUCT_HANDLE_RETAIN(reduct, inductTestViewModel);

    induct_widget_t* root = NULL;
    INDUCT_TEST_ASSERT(induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable),
        REDUCT_HANDLE_NONE(), 0, &root));

    induct_widget_t* child = root->children;
    INDUCT_TEST_ASSERT(child != NULL);

    INDUCT_TEST_ASSERT(!induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_throw),
        REDUCT_HANDLE_NONE(), 0, &root));
    INDUCT_TEST_ASSERT(root->children == child);

    REDUCT_HANDLE_RELEASE(reduct, inductTestViewModel);
    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_call_error_recovers)
{
    reduct_t* reduct = inductTestReduct;

    inductTestViewModel = induct_test_view_alist(reduct, "id", REDUCT_HANDLE_CREATE_STRING(reduct, "before"), NULL);
    REDUCT_HANDLE_RETAIN(reduct, inductTestViewModel);

    induct_widget_t* root = NULL;
    INDUCT_TEST_ASSERT(induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable),
        REDUCT_HANDLE_NONE(), 0, &root));

    INDUCT_TEST_ASSERT(!induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_throw),
        REDUCT_HANDLE_NONE(), 0, &root));

    reduct_handle_t nextModel =
        induct_test_view_alist(reduct, "id", REDUCT_HANDLE_CREATE_STRING(reduct, "after"), NULL);
    REDUCT_HANDLE_RELEASE(reduct, inductTestViewModel);
    inductTestViewModel = nextModel;
    REDUCT_HANDLE_RETAIN(reduct, inductTestViewModel);

    INDUCT_TEST_ASSERT(induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable),
        REDUCT_HANDLE_NONE(), 0, &root));

    INDUCT_TEST_ASSERT(root->id != NULL);
    INDUCT_TEST_ASSERT(reduct_string_is_equal(root->id, "after", 5));

    REDUCT_HANDLE_RELEASE(reduct, inductTestViewModel);
    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_input_ui_state)
{
    reduct_t* reduct = inductTestReduct;

    induct_widget_t* root = induct_widget_new(reduct, NULL);
    induct_widget_t* child = induct_widget_new(reduct, root);
    reduct_string_t* id = reduct_string_lookup(reduct, "panel", 5, REDUCT_STRING_LOOKUP_NONE);
    induct_widget_set_id(child, id);

    root->layout = INDUCT_RECT(0, 0, 200, 100);
    child->layout = INDUCT_RECT(0, 0, 50, 100);

    induct_window_input_t input = {.mouseX = 25.0, .mouseY = 50.0, .mousePressed = true, .mouseInside = true};
    induct_view_input(reduct, root, &input);

    INDUCT_TEST_ASSERT(root->ctx->hovered == child);
    INDUCT_TEST_ASSERT((child->condition & INDUCT_WIDGET_CONDITION_HOVERED) != 0);
    INDUCT_TEST_ASSERT((root->condition & INDUCT_WIDGET_CONDITION_HOVERED) != 0);

    reduct_handle_t uiState = induct_view_ui_state(reduct, root);
    INDUCT_TEST_ASSERT_NEAR(reduct_handle_require_number(reduct, induct_test_view_lookup(uiState, "ui-mouse-x")), 25.0,
        0.000001);
    INDUCT_TEST_ASSERT(REDUCT_HANDLE_IS_TRUE(induct_test_view_lookup(uiState, "ui-mouse-pressed")));

    reduct_handle_t hoverId = induct_test_view_lookup(uiState, "ui-hover-id");
    INDUCT_TEST_ASSERT(!REDUCT_HANDLE_IS_NONE(hoverId));
    INDUCT_TEST_ASSERT(REDUCT_HANDLE_TO_STRING(hoverId) == id);

    input.mouseInside = false;
    input.mousePressed = false;
    induct_view_input(reduct, root, &input);
    INDUCT_TEST_ASSERT(root->ctx->hovered == NULL);
    INDUCT_TEST_ASSERT((child->condition & INDUCT_WIDGET_CONDITION_HOVERED) == 0);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_parses_cursor_props)
{
    reduct_t* reduct = inductTestReduct;

    reduct_handle_t hotspot = REDUCT_HANDLE_FROM_LIST(reduct_list_new_handles(reduct, 2,
        (reduct_handle_t[]){REDUCT_HANDLE_FROM_NUMBER(4.0), REDUCT_HANDLE_FROM_NUMBER(5.0)}));

    inductTestViewModel = induct_test_view_alist(reduct, "id", REDUCT_HANDLE_CREATE_STRING(reduct, "resizer"), "cursor",
        REDUCT_HANDLE_CREATE_STRING(reduct, "ew-resize"), "cursor-image",
        REDUCT_HANDLE_CREATE_STRING(reduct, "assets/images/icons/cross.png"), "cursor-hotspot", hotspot, NULL);
    REDUCT_HANDLE_RETAIN(reduct, inductTestViewModel);

    induct_widget_t* root = NULL;
    induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable), REDUCT_HANDLE_NONE(), 0,
        &root);

    INDUCT_TEST_ASSERT(root != NULL);
    INDUCT_TEST_ASSERT_EQ(root->animTarget.cursor, INDUCT_CURSOR_EW_RESIZE);
    INDUCT_TEST_ASSERT_NEAR(root->animTarget.cursorHotspotX, 4.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(root->animTarget.cursorHotspotY, 5.0, 0.000001);
    INDUCT_TEST_ASSERT_EQ((int64_t)(sizeof(inductViewCursorEntries) / sizeof(inductViewCursorEntries[0])),
        (int64_t)INDUCT_CURSOR_COUNT);
    INDUCT_TEST_ASSERT(root->cursorImage != NULL);
    INDUCT_TEST_ASSERT(reduct_string_is_equal(root->cursorImage, "assets/images/icons/cross.png",
        strlen("assets/images/icons/cross.png")));

    REDUCT_HANDLE_RELEASE(reduct, hotspot);
    REDUCT_HANDLE_RELEASE(reduct, inductTestViewModel);
    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_resolves_cursor)
{
    reduct_t* reduct = inductTestReduct;

    induct_widget_t* root = induct_widget_new(reduct, NULL);
    induct_widget_t* child = induct_widget_new(reduct, root);
    induct_widget_t* grandchild = induct_widget_new(reduct, child);

    root->layout = INDUCT_RECT(0, 0, 200, 100);
    child->layout = INDUCT_RECT(0, 0, 100, 100);
    grandchild->layout = INDUCT_RECT(0, 0, 50, 50);

    INDUCT_TEST_ASSERT_EQ(root->animTarget.cursor, INDUCT_CURSOR_INHERIT);

    root->animTarget.cursor = INDUCT_CURSOR_POINTER;
    grandchild->animTarget.cursor = INDUCT_CURSOR_TEXT;

    reduct_string_t* path = reduct_string_ensure_interned(reduct,
        REDUCT_HANDLE_TO_STRING(REDUCT_HANDLE_CREATE_STRING(reduct, "assets/images/icons/cross.png")));
    induct_widget_set_cursor_image(root, path);
    reduct_string_release(reduct, path);

    induct_window_input_t input = {.mouseX = 25.0, .mouseY = 25.0, .mouseInside = true};
    induct_view_input(reduct, root, &input);

    induct_cursor_t cursor = induct_view_cursor(root);
    INDUCT_TEST_ASSERT_EQ(cursor, INDUCT_CURSOR_TEXT);

    input.mouseX = 75.0;
    input.mouseY = 50.0;
    induct_view_input(reduct, root, &input);

    cursor = induct_view_cursor(root);
    INDUCT_TEST_ASSERT_EQ(cursor, INDUCT_CURSOR_POINTER);

    input.mouseInside = false;
    induct_view_input(reduct, root, &input);

    cursor = induct_view_cursor(root);
    INDUCT_TEST_ASSERT_EQ(cursor, INDUCT_CURSOR_DEFAULT);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_dispatch_click)
{
    reduct_t* reduct = inductTestReduct;

    induct_widget_t* root = induct_widget_new(reduct, NULL);
    induct_widget_t* child = induct_widget_new(reduct, root);
    root->layout = INDUCT_RECT(0, 0, 200, 100);
    child->layout = INDUCT_RECT(0, 0, 50, 100);

    induct_widget_handlers_t handlers;
    induct_widget_handlers_clear(&handlers);
    handlers.onClick = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    induct_widget_set_handlers(child, &handlers);

    inductTestViewHandlerCalls = 0;
    inductTestViewHandlerResult = REDUCT_HANDLE_FROM_NUMBER(42.0);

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

    reduct_handle_t state = induct_view_dispatch(reduct, root, events, 2, REDUCT_HANDLE_NONE(), 1000000000);

    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 1);
    INDUCT_TEST_ASSERT_NEAR(reduct_handle_require_number(reduct, state), 42.0, 0.000001);
    INDUCT_TEST_ASSERT(root->ctx->active == NULL);

    inductTestViewHandlerCalls = 0;
    events[0].button.pressed = true;
    events[1].button.x = 150.0;
    events[1].button.y = 50.0;
    state = induct_view_dispatch(reduct, root, events, 2, REDUCT_HANDLE_NONE(), 2000000000);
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

    induct_widget_handlers_t handlers;
    induct_widget_handlers_clear(&handlers);
    handlers.onEnter = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    handlers.onLeave = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    handlers.onFocus = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    handlers.onBlur = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    induct_widget_set_handlers(child, &handlers);

    inductTestViewHandlerCalls = 0;

    induct_window_input_t input = {.mouseX = 25.0, .mouseY = 50.0, .mousePressed = false, .mouseInside = true};
    induct_view_input(reduct, root, &input);
    induct_view_dispatch(reduct, root, NULL, 0, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 1);

    induct_window_event_t press = {.type = INDUCT_WINDOW_EVENT_BUTTON};
    press.button.x = 25.0;
    press.button.y = 50.0;
    press.button.pressed = true;
    press.button.button = 1;
    induct_view_dispatch(reduct, root, &press, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT(root->ctx->focused == child);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 2);

    induct_window_event_t pressOutside = {.type = INDUCT_WINDOW_EVENT_BUTTON};
    pressOutside.button.x = 150.0;
    pressOutside.button.y = 50.0;
    pressOutside.button.pressed = true;
    pressOutside.button.button = 1;
    induct_view_dispatch(reduct, root, &pressOutside, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT(root->ctx->focused == NULL);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 3);

    input.mouseX = 150.0;
    induct_view_input(reduct, root, &input);
    induct_view_dispatch(reduct, root, NULL, 0, REDUCT_HANDLE_NONE(), 0);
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

    induct_widget_handlers_t handlers;
    induct_widget_handlers_clear(&handlers);
    handlers.onKeyDown = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    handlers.onFocus = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    handlers.onBlur = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    induct_widget_set_handlers(first, &handlers);
    induct_widget_set_handlers(second, &handlers);

    inductTestViewHandlerCalls = 0;

    induct_window_event_t key = {0};
    key.type = INDUCT_WINDOW_EVENT_KEY;
    key.key.key = INDUCT_KEY_A;
    key.key.pressed = true;
    induct_view_dispatch(reduct, root, &key, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 0);

    root->ctx->focused = first;
    induct_view_dispatch(reduct, root, &key, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 1);

    induct_window_event_t tab = {0};
    tab.type = INDUCT_WINDOW_EVENT_KEY;
    tab.key.key = INDUCT_KEY_TAB;
    tab.key.pressed = false;
    induct_view_dispatch(reduct, root, &tab, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT(root->ctx->focused == second);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 3);

    tab.key.modifiers = INDUCT_WINDOW_MODIFIER_SHIFT;
    induct_view_dispatch(reduct, root, &tab, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT(root->ctx->focused == first);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_dispatch_key_activation)
{
    reduct_t* reduct = inductTestReduct;

    induct_widget_t* root = induct_widget_new(reduct, NULL);
    induct_widget_t* child = induct_widget_new(reduct, root);
    child->animTarget.focusable = true;

    induct_widget_handlers_t handlers;
    induct_widget_handlers_clear(&handlers);
    handlers.onClick = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    handlers.onActivate = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    induct_widget_set_handlers(child, &handlers);

    inductTestViewHandlerCalls = 0;
    root->ctx->focused = child;

    induct_window_event_t key = {0};
    key.type = INDUCT_WINDOW_EVENT_KEY;
    key.key.key = INDUCT_KEY_SPACE;
    key.key.pressed = true;
    induct_view_dispatch(reduct, root, &key, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 0);

    key.key.pressed = false;
    induct_view_dispatch(reduct, root, &key, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 1);

    key.key.key = INDUCT_KEY_ENTER;
    key.key.pressed = true;
    induct_view_dispatch(reduct, root, &key, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 2);

    key.key.pressed = false;
    induct_view_dispatch(reduct, root, &key, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 2);

    key.key.key = INDUCT_KEY_A;
    induct_view_dispatch(reduct, root, &key, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 2);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_dispatch_text_input)
{
    reduct_t* reduct = inductTestReduct;

    induct_widget_t* root = induct_widget_new(reduct, NULL);
    induct_widget_t* child = induct_widget_new(reduct, root);
    child->animTarget.focusable = true;

    induct_widget_handlers_t handlers;
    induct_widget_handlers_clear(&handlers);
    induct_widget_handlers_clear(&handlers);
    handlers.onTextInput = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    induct_widget_set_handlers(child, &handlers);

    inductTestViewHandlerCalls = 0;

    induct_window_event_t text = {0};
    text.type = INDUCT_WINDOW_EVENT_TEXT;
    strcpy(text.text.text, "A\xC3\xA9\xF0\x9F\x98\x80");
    text.text.textLength = strlen(text.text.text);

    induct_view_dispatch(reduct, root, &text, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 0);

    root->ctx->focused = child;
    induct_view_dispatch(reduct, root, &text, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 1);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_dispatch_submit_and_activation)
{
    reduct_t* reduct = inductTestReduct;

    induct_widget_t* root = induct_widget_new(reduct, NULL);
    induct_widget_t* child = induct_widget_new(reduct, root);
    child->animTarget.focusable = true;

    induct_widget_handlers_t handlers;
    induct_widget_handlers_clear(&handlers);
    handlers.onActivate = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    handlers.onSubmit = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    induct_widget_set_handlers(child, &handlers);

    inductTestViewHandlerCalls = 0;
    root->ctx->focused = child;

    induct_window_event_t key = {0};
    key.type = INDUCT_WINDOW_EVENT_KEY;
    key.key.key = INDUCT_KEY_SPACE;
    induct_view_dispatch(reduct, root, &key, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 1);

    key.key.key = INDUCT_KEY_ENTER;
    key.key.pressed = true;
    induct_view_dispatch(reduct, root, &key, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 2);

    key.key.pressed = false;
    induct_view_dispatch(reduct, root, &key, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 2);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_dispatch_activation_precedence)
{
    reduct_t* reduct = inductTestReduct;

    induct_widget_t* root = induct_widget_new(reduct, NULL);
    induct_widget_t* child = induct_widget_new(reduct, root);
    root->layout = INDUCT_RECT(0, 0, 200, 100);
    child->layout = INDUCT_RECT(0, 0, 50, 100);

    induct_widget_handlers_t handlers;
    induct_widget_handlers_clear(&handlers);
    handlers.onClick = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    handlers.onActivate = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_handler);
    induct_widget_set_handlers(child, &handlers);

    inductTestViewHandlerCalls = 0;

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
    induct_view_dispatch(reduct, root, events, 2, REDUCT_HANDLE_NONE(), 1000000000);

    INDUCT_TEST_ASSERT_EQ(inductTestViewHandlerCalls, 1);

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

    induct_view_dispatch(reduct, root, &wheel, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT_NEAR(container->scrollY, 50.0, 0.000001);

    for (int i = 0; i < 10; i++)
    {
        induct_view_dispatch(reduct, root, &wheel, 1, REDUCT_HANDLE_NONE(), 0);
    }
    INDUCT_TEST_ASSERT_NEAR(container->scrollY, 200.0, 0.000001);

    wheel.wheel.z = -1.0;
    for (int i = 0; i < 10; i++)
    {
        induct_view_dispatch(reduct, root, &wheel, 1, REDUCT_HANDLE_NONE(), 0);
    }
    INDUCT_TEST_ASSERT_NEAR(container->scrollY, 0.0, 0.000001);

    container->contentHeight = 50.0;
    induct_view_dispatch(reduct, root, &wheel, 1, REDUCT_HANDLE_NONE(), 0);
    INDUCT_TEST_ASSERT_NEAR(container->scrollY, 0.0, 0.000001);

    induct_widget_free(root);
}

static reduct_handle_t induct_test_paint_native(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    (void)reduct;
    (void)argc;
    (void)argv;
    return REDUCT_HANDLE_NONE();
}

INDUCT_TEST_DEFINE(view_call_paint)
{
    reduct_t* reduct = inductTestReduct;

    reduct_handle_t painter = REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_paint_native);
    inductTestViewModel =
        induct_test_view_alist(reduct, "paint", painter, "paint-args", REDUCT_HANDLE_FROM_NUMBER(0.5), NULL);
    REDUCT_HANDLE_RETAIN(reduct, inductTestViewModel);

    induct_widget_t* root = NULL;
    INDUCT_TEST_ASSERT(induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable),
        REDUCT_HANDLE_NONE(), 0, &root));

    INDUCT_TEST_ASSERT(!REDUCT_HANDLE_IS_NONE(root->painter.function));
    INDUCT_TEST_ASSERT(REDUCT_HANDLE_IS_NUMBER(root->painter.args));
    INDUCT_TEST_ASSERT_NEAR(REDUCT_HANDLE_TO_NUMBER(root->painter.args), 0.5, 0.000001);
    INDUCT_TEST_ASSERT((induct_widget_dirty(root) & INDUCT_DIRTY_RENDER) != 0);

    REDUCT_HANDLE_RELEASE(reduct, inductTestViewModel);
    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_call_paint_rejects_non_native)
{
    reduct_t* reduct = inductTestReduct;

    inductTestViewModel = induct_test_view_alist(reduct, "paint", REDUCT_HANDLE_CREATE_STRING(reduct, "spinner"), NULL);
    REDUCT_HANDLE_RETAIN(reduct, inductTestViewModel);

    induct_widget_t* root = NULL;
    volatile bool failed = false;
    reduct_error_t error = REDUCT_ERROR();
    REDUCT_ERROR_TRY(reduct, &error)
    {
        failed = !induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable),
            REDUCT_HANDLE_NONE(), 0, &root);
    }

    INDUCT_TEST_ASSERT(REDUCT_ERROR_SUCCESS(&error));
    INDUCT_TEST_ASSERT(failed);

    REDUCT_HANDLE_RELEASE(reduct, inductTestViewModel);
    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(view_call_font_and_image_props)
{
    reduct_t* reduct = inductTestReduct;

    inductTestViewModel = induct_test_view_alist(reduct, "font", REDUCT_HANDLE_CREATE_STRING(reduct, "/fonts/test.ttf"),
        "image", REDUCT_HANDLE_CREATE_STRING(reduct, "/images/test.png"), "image-fit",
        REDUCT_HANDLE_CREATE_STRING(reduct, "contain"), "image-tint", REDUCT_HANDLE_FROM_NUMBER((double)0x80FFFFFFu),
        "font-weight", REDUCT_HANDLE_FROM_NUMBER(650.0), NULL);
    REDUCT_HANDLE_RETAIN(reduct, inductTestViewModel);

    induct_widget_t* root = NULL;
    induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable), REDUCT_HANDLE_NONE(), 0,
        &root);

    INDUCT_TEST_ASSERT(root != NULL);
    INDUCT_TEST_ASSERT(root->font != NULL);
    INDUCT_TEST_ASSERT(reduct_string_is_equal(root->font, "/fonts/test.ttf", 15));
    INDUCT_TEST_ASSERT(root->image != NULL);
    INDUCT_TEST_ASSERT(reduct_string_is_equal(root->image, "/images/test.png", 16));
    INDUCT_TEST_ASSERT_EQ(root->animTarget.imageFit, INDUCT_IMAGE_FIT_CONTAIN);
    INDUCT_TEST_ASSERT_EQ(root->animTarget.imageTint.argb, 0x80FFFFFFu);
    INDUCT_TEST_ASSERT_NEAR(root->animTarget.fontWeight, 650.0, 0.000001);

    // Clearing the properties releases the strings and restores the defaults.
    inductTestViewModel = induct_test_view_alist(reduct, NULL);
    REDUCT_HANDLE_RETAIN(reduct, inductTestViewModel);
    induct_view_call(reduct, REDUCT_HANDLE_CREATE_NATIVE(reduct, induct_test_view_callable), REDUCT_HANDLE_NONE(), 0,
        &root);

    INDUCT_TEST_ASSERT(root->font == NULL);
    INDUCT_TEST_ASSERT(root->image == NULL);
    INDUCT_TEST_ASSERT(root->animTarget.imageFit == INDUCT_IMAGE_FIT_FILL);
    INDUCT_TEST_ASSERT_EQ(root->animTarget.imageTint.argb, 0xFFFFFFFFu);
    INDUCT_TEST_ASSERT_NEAR(root->animTarget.fontWeight, 0.0, 0.000001);

    REDUCT_HANDLE_RELEASE(reduct, inductTestViewModel);
    induct_widget_free(root);
}

#endif
