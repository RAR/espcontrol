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
  std::string label;   // friendly override or empty (falls back to friendly_name)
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

// Empty stub so subscriptions can call the modal-sync hook and Task 5 ships
// compiling independently. Task 6 replaces the body with the real modal refresh.
inline void ventilation_modal_sync(VentilationCardCtx *ctx) { (void) ctx; }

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

inline bool ventilation_is_active(const VentilationCardCtx *ctx) {
  if (!ctx || !ctx->available) return false;
  if (ctx->is_fan) return ctx->is_on;
  return !ctx->current_mode.empty() && ctx->current_mode != "off";
}

inline void ventilation_update_card(VentilationCardCtx *ctx) {
  if (!ctx) return;
  std::string status = !ctx->status_entity.empty() ? ctx->status_text
                       : ventilation_mode_display(ctx, ctx->current_mode);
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
  ha_subscribe_state(ctx->entity_id,
    std::function<void(esphome::StringRef)>([ctx](esphome::StringRef state) {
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
    }));
  if (ctx->is_fan) {
    ha_subscribe_attribute(ctx->entity_id, std::string("preset_mode"),
      std::function<void(esphome::StringRef)>([ctx](esphome::StringRef v) {
        ctx->current_mode = string_ref_limited(v, HA_STATE_TEXT_MAX_LEN);
        ventilation_update_card(ctx);
      }));
  }
  if (!ctx->status_entity.empty()) {
    ha_subscribe_state(ctx->status_entity,
      std::function<void(esphome::StringRef)>([ctx](esphome::StringRef state) {
        ctx->status_text = string_ref_limited(state, HA_STATE_TEXT_MAX_LEN);
        ventilation_update_card(ctx);
      }));
  }
  if (!ctx->speed_entity.empty()) {
    ha_subscribe_state(ctx->speed_entity,
      std::function<void(esphome::StringRef)>([ctx](esphome::StringRef state) {
        ctx->speed_available = !ha_state_unavailable_ref(state);
        ctx->speed_value = ctx->speed_available ? atof(string_ref_limited(state, 16).c_str()) : 0.0f;
        ventilation_modal_sync(ctx);
      }));
    ha_subscribe_attribute(ctx->speed_entity, std::string("min"),
      std::function<void(esphome::StringRef)>([ctx](esphome::StringRef v) { ctx->speed_min = atof(string_ref_limited(v, 16).c_str()); }));
    ha_subscribe_attribute(ctx->speed_entity, std::string("max"),
      std::function<void(esphome::StringRef)>([ctx](esphome::StringRef v) { ctx->speed_max = atof(string_ref_limited(v, 16).c_str()); }));
    ha_subscribe_attribute(ctx->speed_entity, std::string("step"),
      std::function<void(esphome::StringRef)>([ctx](esphome::StringRef v) { ctx->speed_step = atof(string_ref_limited(v, 16).c_str()); }));
  }
  for (size_t i = 0; i < ctx->reading_count; i++) {
    VentilationReading *reading = &ctx->readings[i];
    ha_subscribe_state(reading->entity_id,
      std::function<void(esphome::StringRef)>([ctx, reading](esphome::StringRef state) {
        reading->value = ha_state_unavailable_ref(state) ? "" : string_ref_limited(state, HA_STATE_TEXT_MAX_LEN);
        ventilation_modal_sync(ctx);
      }));
    ha_subscribe_attribute(reading->entity_id, std::string("unit_of_measurement"),
      std::function<void(esphome::StringRef)>([ctx, reading](esphome::StringRef unit) {
        reading->unit = string_ref_limited(unit, 16);
        ventilation_modal_sync(ctx);
      }));
  }
  if (!ctx->filter_sensor.empty()) {
    ha_subscribe_state(ctx->filter_sensor,
      std::function<void(esphome::StringRef)>([ctx](esphome::StringRef state) {
        ctx->filter_value = ha_state_unavailable_ref(state) ? "" : string_ref_limited(state, HA_STATE_TEXT_MAX_LEN);
        ventilation_modal_sync(ctx);
      }));
    ha_subscribe_attribute(ctx->filter_sensor, std::string("unit_of_measurement"),
      std::function<void(esphome::StringRef)>([ctx](esphome::StringRef unit) {
        ctx->filter_unit = string_ref_limited(unit, 16);
        ventilation_modal_sync(ctx);
      }));
  }
}

struct VentilationModalUi {
  lv_obj_t *overlay = nullptr;
  VentilationCardCtx *ctx = nullptr;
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

inline void ventilation_open_modal(VentilationCardCtx *ctx) {
  if (!ctx) return;
  // Close-button args mirror button_grid_option_select.h's open function so the
  // shell is dismissable (top-right window-close glyph in the card's icon font).
  ControlModalShell shell = control_modal_open_shell(
      ControlModalKind::VENTILATION, ctx->btn, 100,
      ctx->icon_font, "\U000F0156", true, ventilation_hide_modal);
  if (!shell.overlay) return;
  VentilationModalUi &ui = ventilation_modal_ui();
  ui.overlay = shell.overlay;
  ui.ctx = ctx;

  ControlModalLayout &layout = shell.layout;
  lv_coord_t gap = control_modal_scaled_px(12, layout.short_side);
  if (gap < 8) gap = 8;
  lv_coord_t title_y = layout.inset + layout.back_size / 2;

  std::string title = !ctx->label.empty() ? ctx->label : espcontrol_i18n(std::string("Ventilation"));
  lv_obj_t *title_lbl = control_modal_create_title(
      shell.panel, title, shell.content_w - layout.back_size - gap, ctx->label_font, 100);
  lv_obj_align(title_lbl, LV_ALIGN_TOP_MID, 0, title_y - layout.back_size / 2);

  // Task 6 adds: mode row, speed slider, readings grid, filter row.

  lv_obj_move_foreground(ui.overlay);
}
