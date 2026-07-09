#pragma once

// Internal implementation detail for button_grid.h. Include button_grid.h from device YAML.

static constexpr size_t VENTILATION_MAX_MODES = 8;
static constexpr size_t VENTILATION_MAX_READINGS = 6;

struct VentilationMode {
  std::string value;
  std::string label;  // optional friendly label from config
};

struct VentilationReading {
  std::string entity_id;
  std::string label;     // friendly override from config, or empty
  std::string friendly;  // friendly_name fetched from HA when no config label
  std::string value;
  std::string unit;
};

struct VentilationCardCtx {
  lv_obj_t *btn = nullptr;
  lv_obj_t *icon_lbl = nullptr;
  lv_obj_t *text_lbl = nullptr;
  std::string entity_id;
  std::string status_entity;
  std::string speed_entity;
  std::string filter_sensor;
  std::string filter_reset;
  std::string label;
  VentilationMode modes[VENTILATION_MAX_MODES];
  size_t mode_count = 0;
  VentilationReading readings[VENTILATION_MAX_READINGS];
  size_t reading_count = 0;
  std::string current_mode;
  std::string status_text;
  bool available = false;
  bool is_fan = false;
  bool is_on = false;  // fan power state (fan entities report on/off; preset is shown separately)
  float speed_min = 0.0f;
  float speed_max = 100.0f;
  float speed_step = 1.0f;
  float speed_value = 0.0f;
  bool speed_available = false;
  std::string filter_value;
  std::string filter_unit;
  uint32_t accent_color = 0;
  uint32_t secondary_color = 0;
  const lv_font_t *icon_font = nullptr;
  const lv_font_t *label_font = nullptr;
};

// Forward declarations; the real definitions live below the modal UI singleton.
inline void ventilation_modal_sync(VentilationCardCtx *ctx);
inline void ventilation_open_modal(VentilationCardCtx *ctx);

inline void ventilation_parse_modes(const std::string &raw, VentilationCardCtx *ctx) {
  if (!ctx) return;
  ctx->mode_count = 0;
  size_t start = 0;
  while (start <= raw.length() && ctx->mode_count < VENTILATION_MAX_MODES) {
    size_t end = raw.find('|', start);
    if (end == std::string::npos) end = raw.length();
    std::string entry = raw.substr(start, end - start);
    if (!entry.empty()) {
      size_t eq = entry.find('=');
      VentilationMode &m = ctx->modes[ctx->mode_count++];
      m.value = eq == std::string::npos ? entry : entry.substr(0, eq);
      m.label = eq == std::string::npos ? "" : entry.substr(eq + 1);
    }
    if (end >= raw.length()) break;
    start = end + 1;
  }
}

inline void ventilation_parse_readings(const std::string &raw, VentilationCardCtx *ctx) {
  if (!ctx) return;
  ctx->reading_count = 0;
  size_t start = 0;
  while (start <= raw.length() && ctx->reading_count < VENTILATION_MAX_READINGS) {
    size_t end = raw.find('|', start);
    if (end == std::string::npos) end = raw.length();
    std::string entry = raw.substr(start, end - start);
    if (!entry.empty()) {
      size_t eq = entry.find('=');
      VentilationReading &r = ctx->readings[ctx->reading_count++];
      r.entity_id = eq == std::string::npos ? entry : entry.substr(0, eq);
      r.label = eq == std::string::npos ? "" : entry.substr(eq + 1);
    }
    if (end >= raw.length()) break;
    start = end + 1;
  }
}

inline std::string ventilation_mode_display(const VentilationCardCtx *ctx, const std::string &value) {
  if (ctx) {
    for (size_t i = 0; i < ctx->mode_count; i++) {
      if (ctx->modes[i].value == value && !ctx->modes[i].label.empty()) return ctx->modes[i].label;
    }
  }
  if (value.empty()) return "";
  return espcontrol_i18n(sentence_cap_text(value));
}

// Mode used for display and highlight. A fan reporting off shows "off" instead
// of a stale preset (carry-over from the Task 5 review).
inline std::string ventilation_effective_mode(const VentilationCardCtx *ctx) {
  if (!ctx) return "";
  if (ctx->is_fan && !ctx->is_on) return "off";
  return ctx->current_mode;
}

inline bool ventilation_is_active(const VentilationCardCtx *ctx) {
  if (!ctx || !ctx->available) return false;
  if (ctx->is_fan) return ctx->is_on;
  return !ctx->current_mode.empty() && ctx->current_mode != "off";
}

inline void ventilation_update_card(VentilationCardCtx *ctx) {
  if (!ctx) return;
  std::string status = !ctx->status_entity.empty() ? ctx->status_text
                       : ventilation_mode_display(ctx, ventilation_effective_mode(ctx));
  if (!ctx->available) status = espcontrol_i18n(std::string("Unavailable"));
  if (ctx->text_lbl) set_wrapped_button_label_text(ctx->text_lbl, status.c_str());
  if (ctx->btn) set_card_checked_state(ctx->btn, ventilation_is_active(ctx));
}

inline const char *ventilation_card_icon(const ParsedCfg &p) {
  return (!p.icon.empty() && p.icon != "Auto")
    ? find_icon(p.icon.c_str())
    : find_icon("Fan");
}

inline std::string ventilation_card_label(const ParsedCfg &p) {
  if (!p.label.empty()) return p.label;
  return espcontrol_i18n(std::string("Ventilation"));
}

inline void setup_ventilation_card(BtnSlot &s, const ParsedCfg &p) {
  if (s.text_lbl) lv_label_set_text(s.text_lbl, ventilation_card_label(p).c_str());
  if (s.icon_lbl) lv_label_set_text(s.icon_lbl, ventilation_card_icon(p));
  apply_push_button_transition(s.btn);
}

inline VentilationCardCtx *create_ventilation_card_context(const BtnSlot &s, const ParsedCfg &p,
                                                           uint32_t accent_color,
                                                           uint32_t secondary_color) {
  VentilationCardCtx *ctx = new VentilationCardCtx();
  ctx->btn = s.btn;
  ctx->icon_lbl = s.icon_lbl;
  ctx->text_lbl = s.text_lbl;
  ctx->entity_id = p.entity;
  ctx->status_entity = p.sensor;
  ctx->speed_entity = cfg_option_value(p.options, VENTILATION_SPEED_OPTION);
  ctx->filter_sensor = cfg_option_value(p.options, VENTILATION_FILTER_SENSOR_OPTION);
  ctx->filter_reset = cfg_option_value(p.options, VENTILATION_FILTER_RESET_OPTION);
  ctx->label = ventilation_card_label(p);
  ctx->is_fan = ctx->entity_id.compare(0, 4, "fan.") == 0;
  ctx->accent_color = accent_color;
  ctx->secondary_color = secondary_color;
  ctx->icon_font = s.icon_lbl ? lv_obj_get_style_text_font(s.icon_lbl, LV_PART_MAIN) : nullptr;
  ctx->label_font = s.text_lbl ? lv_obj_get_style_text_font(s.text_lbl, LV_PART_MAIN) : nullptr;
  ventilation_parse_modes(cfg_option_value(p.options, VENTILATION_MODES_OPTION), ctx);
  ventilation_parse_readings(cfg_option_value(p.options, VENTILATION_READINGS_OPTION), ctx);
  if (s.btn) lv_obj_set_user_data(s.btn, ctx);
  return ctx;
}

inline void subscribe_ventilation_card_state(VentilationCardCtx *ctx) {
  if (!ctx || ctx->entity_id.empty()) return;
  // Generation guard (mirrors subscribe_climate_control_state): stale callbacks
  // after a reconnect must not touch UI that has since been rebuilt.
  const uint32_t generation = ha_subscription_generation();
  auto active = [generation]() { return generation == ha_subscription_generation(); };
  ha_subscribe_state(ctx->entity_id,
    std::function<void(esphome::StringRef)>([ctx, active](esphome::StringRef state) {
      if (!active()) return;
      std::string text = string_ref_limited(state, HA_STATE_TEXT_MAX_LEN);
      bool unavailable = ha_state_unavailable_ref(state);
      ctx->available = !unavailable;
      if (ctx->is_fan) {
        ctx->is_on = !unavailable && text == "on";
        if (unavailable) ctx->current_mode = "";
      } else {
        ctx->current_mode = unavailable ? "" : text;
      }
      ventilation_update_card(ctx);
      ventilation_modal_sync(ctx);
    }));
  if (ctx->is_fan) {
    ha_subscribe_attribute(ctx->entity_id, std::string("preset_mode"),
      std::function<void(esphome::StringRef)>([ctx, active](esphome::StringRef v) {
        if (!active()) return;
        ctx->current_mode = string_ref_limited(v, HA_STATE_TEXT_MAX_LEN);
        ventilation_update_card(ctx);
        ventilation_modal_sync(ctx);
      }));
  }
  if (!ctx->status_entity.empty()) {
    ha_subscribe_state(ctx->status_entity,
      std::function<void(esphome::StringRef)>([ctx, active](esphome::StringRef state) {
        if (!active()) return;
        ctx->status_text = string_ref_limited(state, HA_STATE_TEXT_MAX_LEN);
        ventilation_update_card(ctx);
      }));
  }
  if (!ctx->speed_entity.empty()) {
    ha_subscribe_state(ctx->speed_entity,
      std::function<void(esphome::StringRef)>([ctx, active](esphome::StringRef state) {
        if (!active()) return;
        ctx->speed_available = !ha_state_unavailable_ref(state);
        ctx->speed_value = ctx->speed_available ? atof(string_ref_limited(state, 16).c_str()) : 0.0f;
        ventilation_modal_sync(ctx);
      }));
    ha_subscribe_attribute(ctx->speed_entity, std::string("min"),
      std::function<void(esphome::StringRef)>([ctx, active](esphome::StringRef v) {
        if (!active()) return;
        ctx->speed_min = atof(string_ref_limited(v, 16).c_str());
        ventilation_modal_sync(ctx);
      }));
    ha_subscribe_attribute(ctx->speed_entity, std::string("max"),
      std::function<void(esphome::StringRef)>([ctx, active](esphome::StringRef v) {
        if (!active()) return;
        ctx->speed_max = atof(string_ref_limited(v, 16).c_str());
        ventilation_modal_sync(ctx);
      }));
    ha_subscribe_attribute(ctx->speed_entity, std::string("step"),
      std::function<void(esphome::StringRef)>([ctx, active](esphome::StringRef v) {
        if (!active()) return;
        ctx->speed_step = atof(string_ref_limited(v, 16).c_str());
        ventilation_modal_sync(ctx);
      }));
  }
  for (size_t i = 0; i < ctx->reading_count; i++) {
    VentilationReading *reading = &ctx->readings[i];
    ha_subscribe_state(reading->entity_id,
      std::function<void(esphome::StringRef)>([ctx, reading, active](esphome::StringRef state) {
        if (!active()) return;
        reading->value = ha_state_unavailable_ref(state) ? "" : string_ref_limited(state, HA_STATE_TEXT_MAX_LEN);
        ventilation_modal_sync(ctx);
      }));
    ha_subscribe_attribute(reading->entity_id, std::string("unit_of_measurement"),
      std::function<void(esphome::StringRef)>([ctx, reading, active](esphome::StringRef unit) {
        if (!active()) return;
        reading->unit = string_ref_limited(unit, 16);
        ventilation_modal_sync(ctx);
      }));
    if (reading->label.empty()) {
      // Cache the friendly name on the ctx (not a modal label) so a rebuilt or
      // closed modal can never leave a dangling label pointer in this callback.
      ha_subscribe_attribute(reading->entity_id, std::string("friendly_name"),
        std::function<void(esphome::StringRef)>([ctx, reading, active](esphome::StringRef name) {
          if (!active()) return;
          reading->friendly = string_ref_limited(name, HA_FRIENDLY_NAME_MAX_LEN);
          ventilation_modal_sync(ctx);
        }));
    }
  }
  if (!ctx->filter_sensor.empty()) {
    ha_subscribe_state(ctx->filter_sensor,
      std::function<void(esphome::StringRef)>([ctx, active](esphome::StringRef state) {
        if (!active()) return;
        ctx->filter_value = ha_state_unavailable_ref(state) ? "" : string_ref_limited(state, HA_STATE_TEXT_MAX_LEN);
        ventilation_modal_sync(ctx);
      }));
    ha_subscribe_attribute(ctx->filter_sensor, std::string("unit_of_measurement"),
      std::function<void(esphome::StringRef)>([ctx, active](esphome::StringRef unit) {
        if (!active()) return;
        ctx->filter_unit = string_ref_limited(unit, 16);
        ventilation_modal_sync(ctx);
      }));
  }
}

// Pre-sized click context (no per-row heap allocation, per the modals check).
struct VentilationModeClick {
  VentilationCardCtx *ctx = nullptr;
  char value[32] = {0};
};

struct VentilationModalUi {
  lv_obj_t *overlay = nullptr;
  VentilationCardCtx *ctx = nullptr;
  lv_obj_t *mode_rows[VENTILATION_MAX_MODES] = {nullptr};
  VentilationModeClick mode_clicks[VENTILATION_MAX_MODES];
  lv_obj_t *speed_slider = nullptr;
  lv_obj_t *speed_value_lbl = nullptr;
  lv_obj_t *reading_name_lbls[VENTILATION_MAX_READINGS] = {nullptr};
  lv_obj_t *reading_lbls[VENTILATION_MAX_READINGS] = {nullptr};
  lv_obj_t *filter_lbl = nullptr;
};

inline VentilationModalUi &ventilation_modal_ui() {
  static VentilationModalUi ui;
  return ui;
}

inline void ventilation_hide_modal() {
  VentilationModalUi &ui = ventilation_modal_ui();
  control_modal_delete_overlay(ControlModalKind::VENTILATION, ui.overlay);
  ui = VentilationModalUi();
}

// ── Service senders ──────────────────────────────────────────────────

inline const char *ventilation_mode_service(const std::string &entity_id) {
  if (entity_id.compare(0, 13, "input_select.") == 0) return "input_select.select_option";
  if (entity_id.compare(0, 7, "select.") == 0) return "select.select_option";
  return nullptr;
}

inline void ventilation_send_mode(VentilationCardCtx *ctx, const std::string &value) {
  if (!ctx || value.empty()) return;
  if (ctx->is_fan) {
    // Presets can't turn a fan off; keep v1 simple (off -> turn_off, else preset).
    if (value == "off") {
      ha_send_entity_action(ctx->entity_id, "fan.turn_off");
      ctx->is_on = false;
    } else {
      ha_send_entity_action(ctx->entity_id, "fan.set_preset_mode", "preset_mode", value.c_str());
      ctx->is_on = true;
      ctx->current_mode = value;
    }
  } else {
    const char *service = ventilation_mode_service(ctx->entity_id);
    if (!service) return;
    ha_send_entity_action(ctx->entity_id, service, "option", value.c_str());
    ctx->current_mode = value;
  }
  ventilation_update_card(ctx);
}

inline void ventilation_send_speed(VentilationCardCtx *ctx, float value) {
  if (!ctx || ctx->speed_entity.empty()) return;
  const char *service = ctx->speed_entity.compare(0, 13, "input_number.") == 0
                            ? "input_number.set_value" : "number.set_value";
  char buf[24];
  snprintf(buf, sizeof(buf), "%g", value);
  ha_send_entity_action(ctx->speed_entity, service, "value", buf);
  ctx->speed_value = value;
}

// ── Value formatting helpers ─────────────────────────────────────────

inline std::string ventilation_value_with_unit(const std::string &value, const std::string &unit) {
  if (value.empty()) return "--";
  return unit.empty() ? value : (value + " " + unit);
}

inline std::string ventilation_reading_name(const VentilationReading &r) {
  if (!r.label.empty()) return r.label;
  if (!r.friendly.empty()) return r.friendly;
  return r.entity_id;
}

inline std::string ventilation_speed_text(const VentilationCardCtx *ctx) {
  if (!ctx || !ctx->speed_available) return "--";
  char buf[24];
  snprintf(buf, sizeof(buf), "%g", ctx->speed_value);
  return std::string(buf);
}

inline float ventilation_speed_step(const VentilationCardCtx *ctx) {
  float step = ctx ? ctx->speed_step : 1.0f;
  return step > 0.001f ? step : 0.001f;
}

// ── Filter-reset confirmation dialog ─────────────────────────────────

struct VentilationConfirmUi {
  lv_obj_t *overlay = nullptr;
  VentilationCardCtx *ctx = nullptr;
};

inline VentilationConfirmUi &ventilation_confirm_ui() {
  static VentilationConfirmUi ui;
  return ui;
}

inline void ventilation_hide_confirm() {
  VentilationConfirmUi &ui = ventilation_confirm_ui();
  control_modal_delete_overlay(ControlModalKind::VENTILATION_CONFIRM, ui.overlay);
  ui = VentilationConfirmUi();
}

// The confirm shell opens through control_modal_open_shell, which tears down the
// ventilation modal. To "return to the ventilation modal" (No, Yes, or close X)
// we reopen it after the confirm is dismissed, restoring it as the active modal.
inline void ventilation_confirm_dismiss(bool do_reset) {
  VentilationConfirmUi &ui = ventilation_confirm_ui();
  VentilationCardCtx *ctx = ui.ctx;
  if (do_reset && ctx && !ctx->filter_reset.empty()) {
    ha_send_entity_action(ctx->filter_reset,
        ctx->filter_reset.compare(0, 13, "input_button.") == 0 ? "input_button.press" : "button.press");
  }
  ventilation_hide_confirm();
  if (ctx) ventilation_open_modal(ctx);
}

inline void ventilation_confirm_cancel() { ventilation_confirm_dismiss(false); }

inline void ventilation_open_confirm(VentilationCardCtx *ctx) {
  if (!ctx || ctx->filter_reset.empty()) return;
  // Nesting/restore mirrors alarm's PIN overlay: a fresh shell with its own kind
  // whose close path returns to the parent (button_grid_alarm.h:1076-1079).
  ControlModalShell shell = control_modal_open_shell(
      ControlModalKind::VENTILATION_CONFIRM, ctx->btn, 100,
      ctx->icon_font, "\U000F0156", true, ventilation_confirm_cancel);
  if (!shell.overlay) return;
  VentilationConfirmUi &ui = ventilation_confirm_ui();
  ui.overlay = shell.overlay;
  ui.ctx = ctx;

  // Layout mirrors switch_confirmation_open_modal (button_grid_confirm.h:90-150).
  ControlModalLayout &layout = shell.layout;
  lv_coord_t content_w = shell.content_w;
  lv_coord_t button_gap = control_modal_scaled_px(12, layout.short_side);
  if (button_gap < 8) button_gap = 8;
  lv_coord_t message_button_gap = control_modal_scaled_px(28, layout.short_side);
  if (message_button_gap < 18) message_button_gap = 18;
  lv_coord_t button_h = control_modal_scaled_px(52, layout.short_side);
  if (button_h < 36) button_h = 36;
  lv_coord_t button_max_w = (content_w - button_gap) / 2;
  if (button_max_w < 48) button_max_w = content_w;
  lv_coord_t button_min_w = button_h + control_modal_scaled_px(16, layout.short_side);
  if (button_min_w < 56) button_min_w = 56;
  if (button_min_w > button_max_w) button_min_w = button_max_w;

  lv_obj_t *message_lbl = lv_label_create(shell.panel);
  lv_label_set_text(message_lbl, espcontrol_i18n(std::string("Reset filter timer?")).c_str());
  lv_label_set_long_mode(message_lbl, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(message_lbl, content_w);
  lv_obj_set_style_text_color(message_lbl, lv_color_hex(DARK_TEXT_PRIMARY), LV_PART_MAIN);
  lv_obj_set_style_text_align(message_lbl, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
  if (ctx->label_font) lv_obj_set_style_text_font(message_lbl, ctx->label_font, LV_PART_MAIN);

  lv_obj_t *no_btn = control_modal_create_text_button(
      shell.panel, espcontrol_i18n(std::string("No")), button_max_w, button_min_w, button_h,
      button_h / 2, DARK_BORDER, ctx->label_font);
  uint32_t confirm_color = ctx->accent_color;
  lv_obj_t *yes_btn = control_modal_create_text_button(
      shell.panel, espcontrol_i18n(std::string("Yes")), button_max_w, button_min_w, button_h,
      button_h / 2, confirm_color, ctx->label_font);
  lv_obj_t *yes_label = lv_obj_get_child(yes_btn, 0);
  if (yes_label) {
    lv_obj_set_style_text_color(
        yes_label, lv_color_hex(readable_text_color_for_bg(confirm_color)), LV_PART_MAIN);
  }

  lv_obj_update_layout(message_lbl);
  lv_obj_update_layout(no_btn);
  lv_obj_update_layout(yes_btn);
  lv_coord_t message_h = lv_obj_get_height(message_lbl);
  lv_coord_t no_w = lv_obj_get_width(no_btn);
  lv_coord_t no_h = lv_obj_get_height(no_btn);
  lv_coord_t yes_w = lv_obj_get_width(yes_btn);
  lv_coord_t yes_h = lv_obj_get_height(yes_btn);
  lv_coord_t action_h = no_h > yes_h ? no_h : yes_h;
  lv_coord_t group_h = message_h + message_button_gap + action_h;
  lv_coord_t group_top = (layout.panel_h - group_h) / 2;
  lv_coord_t top_limit = layout.inset + layout.back_size + message_button_gap;
  if (group_top < top_limit) group_top = top_limit;
  lv_coord_t bottom_limit = layout.panel_h - layout.inset;
  if (group_top + group_h > bottom_limit) group_top = bottom_limit - group_h;
  if (group_top < layout.inset) group_top = layout.inset;

  lv_coord_t message_y = group_top + message_h / 2 - layout.panel_h / 2;
  lv_coord_t action_y = group_top + message_h + message_button_gap + action_h / 2 - layout.panel_h / 2;
  lv_coord_t action_w = no_w + button_gap + yes_w;
  lv_coord_t no_x = -action_w / 2 + no_w / 2;
  lv_coord_t yes_x = action_w / 2 - yes_w / 2;
  lv_obj_align(message_lbl, LV_ALIGN_CENTER, 0, message_y);
  lv_obj_align(no_btn, LV_ALIGN_CENTER, no_x, action_y);
  lv_obj_align(yes_btn, LV_ALIGN_CENTER, yes_x, action_y);

  lv_obj_add_event_cb(no_btn, [](lv_event_t *) {
    ventilation_confirm_dismiss(false);
  }, LV_EVENT_CLICKED, nullptr);
  lv_obj_add_event_cb(yes_btn, [](lv_event_t *) {
    ventilation_confirm_dismiss(true);
  }, LV_EVENT_CLICKED, nullptr);

  lv_obj_move_foreground(ui.overlay);
}

// ── Row-building helpers for the modal body ──────────────────────────

inline lv_obj_t *ventilation_make_row(lv_obj_t *parent, lv_coord_t w, lv_coord_t h) {
  lv_obj_t *row = lv_obj_create(parent);
  lv_obj_set_size(row, w, h);
  lv_obj_set_style_bg_color(row, lv_color_hex(SECONDARY_GREY), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(row, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(row, 0, LV_PART_MAIN);
  lv_obj_set_style_shadow_width(row, 0, LV_PART_MAIN);
  lv_obj_set_style_radius(row, h / 3, LV_PART_MAIN);
  lv_obj_set_style_pad_all(row, 0, LV_PART_MAIN);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
  return row;
}

inline lv_obj_t *ventilation_row_name_label(lv_obj_t *row, lv_coord_t row_w, lv_coord_t row_h,
                                            const std::string &text, const lv_font_t *font) {
  lv_obj_t *lbl = lv_label_create(row);
  lv_label_set_text(lbl, text.c_str());
  lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
  lv_obj_set_width(lbl, row_w * 55 / 100);
  lv_obj_set_style_text_color(lbl, lv_color_hex(DARK_TEXT_PRIMARY), LV_PART_MAIN);
  lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN);
  if (font) lv_obj_set_style_text_font(lbl, font, LV_PART_MAIN);
  lv_obj_align(lbl, LV_ALIGN_LEFT_MID, row_h / 3, 0);
  return lbl;
}

inline lv_obj_t *ventilation_row_value_label(lv_obj_t *row, lv_coord_t row_w, lv_coord_t row_h,
                                             const std::string &text, const lv_font_t *font) {
  lv_obj_t *lbl = lv_label_create(row);
  lv_label_set_text(lbl, text.c_str());
  lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
  lv_obj_set_width(lbl, row_w * 40 / 100);
  lv_obj_set_style_text_color(lbl, lv_color_hex(DARK_TEXT_PRIMARY), LV_PART_MAIN);
  lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN);
  if (font) lv_obj_set_style_text_font(lbl, font, LV_PART_MAIN);
  lv_obj_align(lbl, LV_ALIGN_RIGHT_MID, -row_h / 3, 0);
  return lbl;
}

// ── Live sync of the open modal from ctx state ───────────────────────

inline void ventilation_modal_sync(VentilationCardCtx *ctx) {
  VentilationModalUi &ui = ventilation_modal_ui();
  if (!ctx || ui.ctx != ctx || !ui.overlay) return;

  std::string eff = ventilation_effective_mode(ctx);
  for (size_t i = 0; i < ctx->mode_count; i++) {
    if (!ui.mode_rows[i]) continue;
    bool row_active = ctx->modes[i].value == eff;
    lv_obj_set_style_bg_color(
        ui.mode_rows[i], lv_color_hex(row_active ? ctx->accent_color : SECONDARY_GREY), LV_PART_MAIN);
  }

  if (ui.speed_slider) {
    if (ctx->speed_available) lv_obj_clear_state(ui.speed_slider, LV_STATE_DISABLED);
    else lv_obj_add_state(ui.speed_slider, LV_STATE_DISABLED);
    // Don't fight the user's drag.
    if (!lv_obj_has_state(ui.speed_slider, LV_STATE_PRESSED)) {
      float step = ventilation_speed_step(ctx);
      int steps = (int) ((ctx->speed_max - ctx->speed_min) / step);
      if (steps < 1) steps = 1;
      int pos = (int) ((ctx->speed_value - ctx->speed_min) / step + 0.5f);
      if (pos < 0) pos = 0;
      if (pos > steps) pos = steps;
      lv_slider_set_value(ui.speed_slider, pos, LV_ANIM_OFF);
      if (ui.speed_value_lbl) lv_label_set_text(ui.speed_value_lbl, ventilation_speed_text(ctx).c_str());
    }
  }

  for (size_t i = 0; i < ctx->reading_count; i++) {
    if (ui.reading_name_lbls[i])
      lv_label_set_text(ui.reading_name_lbls[i], ventilation_reading_name(ctx->readings[i]).c_str());
    if (ui.reading_lbls[i])
      lv_label_set_text(ui.reading_lbls[i],
                        ventilation_value_with_unit(ctx->readings[i].value, ctx->readings[i].unit).c_str());
  }

  if (ui.filter_lbl)
    lv_label_set_text(ui.filter_lbl, ventilation_value_with_unit(ctx->filter_value, ctx->filter_unit).c_str());
}

inline void ventilation_open_modal(VentilationCardCtx *ctx) {
  if (!ctx) return;
  // Close-button args mirror button_grid_option_select.h's open function so the
  // shell is dismissable (top-right window-close glyph in the card's icon font).
  ControlModalShell shell = control_modal_open_shell(
      ControlModalKind::VENTILATION, ctx->btn, 100,
      ctx->icon_font, "\U000F0156", true, ventilation_hide_modal);
  if (!shell.overlay) return;
  VentilationModalUi &ui = ventilation_modal_ui();
  ui = VentilationModalUi();  // clear stale widget pointers from a prior open
  ui.overlay = shell.overlay;
  ui.ctx = ctx;

  ControlModalLayout &layout = shell.layout;
  lv_coord_t content_w = shell.content_w;
  lv_coord_t gap = control_modal_scaled_px(12, layout.short_side);
  if (gap < 8) gap = 8;
  lv_coord_t row_h = control_modal_scaled_px(48, layout.short_side);
  if (row_h < 34) row_h = 34;
  lv_coord_t row_radius = row_h / 3;
  lv_coord_t title_y = layout.inset + layout.back_size / 2;

  std::string title = !ctx->label.empty() ? ctx->label : espcontrol_i18n(std::string("Ventilation"));
  lv_obj_t *title_lbl = control_modal_create_title(
      shell.panel, title, content_w - layout.back_size - gap, ctx->label_font, 100);
  lv_obj_align(title_lbl, LV_ALIGN_TOP_MID, 0, title_y - layout.back_size / 2);

  lv_coord_t list_y = layout.inset + layout.back_size + gap;
  lv_coord_t list_h = layout.panel_h - list_y - layout.inset;
  if (list_h < row_h) list_h = row_h;
  lv_obj_t *list = control_modal_create_scroll_list(shell.panel, content_w, list_h, gap);
  lv_obj_align(list, LV_ALIGN_TOP_LEFT, layout.inset, list_y);

  // Mode rows (option_select pattern) — only when modes are configured.
  std::string eff = ventilation_effective_mode(ctx);
  for (size_t i = 0; i < ctx->mode_count; i++) {
    bool row_active = ctx->modes[i].value == eff;
    lv_obj_t *btn = control_modal_create_list_row(
        list, ventilation_mode_display(ctx, ctx->modes[i].value), row_active, row_h, row_radius,
        ctx->accent_color, SECONDARY_GREY, ctx->label_font, 100);
    ui.mode_rows[i] = btn;
    ui.mode_clicks[i].ctx = ctx;
    strncpy(ui.mode_clicks[i].value, ctx->modes[i].value.c_str(), sizeof(ui.mode_clicks[i].value) - 1);
    ui.mode_clicks[i].value[sizeof(ui.mode_clicks[i].value) - 1] = '\0';
    lv_obj_add_event_cb(btn, [](lv_event_t *e) {
      VentilationModeClick *click = (VentilationModeClick *) lv_event_get_user_data(e);
      if (!click || !click->ctx) return;
      ventilation_send_mode(click->ctx, std::string(click->value));
      ventilation_modal_sync(click->ctx);
    }, LV_EVENT_CLICKED, &ui.mode_clicks[i]);
  }

  // Speed section — only when a speed entity is configured.
  if (!ctx->speed_entity.empty()) {
    lv_obj_t *row = ventilation_make_row(list, content_w, row_h);
    ventilation_row_name_label(row, content_w, row_h, espcontrol_i18n(std::string("Speed")), ctx->label_font);
    ui.speed_value_lbl = ventilation_row_value_label(
        row, content_w, row_h, ventilation_speed_text(ctx), ctx->label_font);

    lv_obj_t *slider = lv_slider_create(list);
    lv_obj_set_width(slider, content_w);
    lv_coord_t slider_h = control_modal_scaled_px(16, layout.short_side);
    if (slider_h < 12) slider_h = 12;
    lv_obj_set_height(slider, slider_h);
    // Styling copied from button_grid_sliders.h's cover_control_style_slider
    // (visible accent indicator on a grey track); the send path is our own.
    cover_control_style_slider(slider, ctx->accent_color);
    float step = ventilation_speed_step(ctx);
    int steps = (int) ((ctx->speed_max - ctx->speed_min) / step);
    if (steps < 1) steps = 1;
    lv_slider_set_range(slider, 0, steps);
    int pos = (int) ((ctx->speed_value - ctx->speed_min) / step + 0.5f);
    if (pos < 0) pos = 0;
    if (pos > steps) pos = steps;
    lv_slider_set_value(slider, pos, LV_ANIM_OFF);
    if (!ctx->speed_available) lv_obj_add_state(slider, LV_STATE_DISABLED);
    ui.speed_slider = slider;
    lv_obj_add_event_cb(slider, [](lv_event_t *e) {
      lv_obj_t *s = static_cast<lv_obj_t *>(lv_event_get_target(e));
      VentilationModalUi &ui = ventilation_modal_ui();
      if (!ui.ctx) return;
      float v = ui.ctx->speed_min + lv_slider_get_value(s) * ventilation_speed_step(ui.ctx);
      char buf[24];
      snprintf(buf, sizeof(buf), "%g", v);
      if (ui.speed_value_lbl) lv_label_set_text(ui.speed_value_lbl, buf);
    }, LV_EVENT_VALUE_CHANGED, nullptr);
    lv_obj_add_event_cb(slider, [](lv_event_t *e) {
      lv_obj_t *s = static_cast<lv_obj_t *>(lv_event_get_target(e));
      VentilationModalUi &ui = ventilation_modal_ui();
      if (!ui.ctx) return;
      float v = ui.ctx->speed_min + lv_slider_get_value(s) * ventilation_speed_step(ui.ctx);
      ventilation_send_speed(ui.ctx, v);
    }, LV_EVENT_RELEASED, nullptr);
  }

  // Readings — one row each.
  for (size_t i = 0; i < ctx->reading_count; i++) {
    lv_obj_t *row = ventilation_make_row(list, content_w, row_h);
    ui.reading_name_lbls[i] = ventilation_row_name_label(
        row, content_w, row_h, ventilation_reading_name(ctx->readings[i]), ctx->label_font);
    ui.reading_lbls[i] = ventilation_row_value_label(
        row, content_w, row_h,
        ventilation_value_with_unit(ctx->readings[i].value, ctx->readings[i].unit), ctx->label_font);
  }

  // Filter section — only when a filter sensor or reset is configured.
  if (!ctx->filter_sensor.empty() || !ctx->filter_reset.empty()) {
    lv_obj_t *row = ventilation_make_row(list, content_w, row_h);
    ventilation_row_name_label(row, content_w, row_h, espcontrol_i18n(std::string("Filter")), ctx->label_font);
    ui.filter_lbl = ventilation_row_value_label(
        row, content_w, row_h,
        ventilation_value_with_unit(ctx->filter_value, ctx->filter_unit), ctx->label_font);
    if (!ctx->filter_reset.empty()) {
      lv_obj_t *reset_btn = control_modal_create_text_button(
          list, espcontrol_i18n(std::string("Reset")), content_w,
          control_modal_scaled_px(56, layout.short_side), row_h, row_radius,
          ctx->secondary_color, ctx->label_font);
      lv_obj_add_event_cb(reset_btn, [](lv_event_t *) {
        VentilationModalUi &ui = ventilation_modal_ui();
        if (ui.ctx) ventilation_open_confirm(ui.ctx);
      }, LV_EVENT_CLICKED, nullptr);
    }
  }

  lv_obj_move_foreground(ui.overlay);
}
