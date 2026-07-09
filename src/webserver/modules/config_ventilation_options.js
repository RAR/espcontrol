// ── Ventilation Card Options ───────────────────────────────────────
// @web-module-requires: config_option_core

var VENTILATION_MODES_OPTION = "vent_modes";
var VENTILATION_SPEED_OPTION = "vent_speed";
var VENTILATION_READINGS_OPTION = "vent_readings";
var VENTILATION_FILTER_SENSOR_OPTION = "vent_filter_sensor";
var VENTILATION_FILTER_RESET_OPTION = "vent_filter_reset";
var VENTILATION_OPTION_NAMES = [
  VENTILATION_MODES_OPTION,
  VENTILATION_SPEED_OPTION,
  VENTILATION_READINGS_OPTION,
  VENTILATION_FILTER_SENSOR_OPTION,
  VENTILATION_FILTER_RESET_OPTION,
];

function ventilationModes(b) {
  return configOptionValue(b && b.options, VENTILATION_MODES_OPTION);
}
function setVentilationModes(b, value) {
  b.options = setConfigOptionValue(b.options, VENTILATION_MODES_OPTION, value);
}
function ventilationSpeedEntity(b) {
  return configOptionValue(b && b.options, VENTILATION_SPEED_OPTION);
}
function setVentilationSpeedEntity(b, value) {
  b.options = setConfigOptionValue(b.options, VENTILATION_SPEED_OPTION, value);
}
function ventilationReadings(b) {
  return configOptionValue(b && b.options, VENTILATION_READINGS_OPTION);
}
function setVentilationReadings(b, value) {
  b.options = setConfigOptionValue(b.options, VENTILATION_READINGS_OPTION, value);
}
function ventilationFilterSensor(b) {
  return configOptionValue(b && b.options, VENTILATION_FILTER_SENSOR_OPTION);
}
function setVentilationFilterSensor(b, value) {
  b.options = setConfigOptionValue(b.options, VENTILATION_FILTER_SENSOR_OPTION, value);
}
function ventilationFilterReset(b) {
  return configOptionValue(b && b.options, VENTILATION_FILTER_RESET_OPTION);
}
function setVentilationFilterReset(b, value) {
  b.options = setConfigOptionValue(b.options, VENTILATION_FILTER_RESET_OPTION, value);
}

function normalizeVentilationOptions(options) {
  var out = "";
  for (var i = 0; i < VENTILATION_OPTION_NAMES.length; i++) {
    var name = VENTILATION_OPTION_NAMES[i];
    var value = configOptionValue(options, name);
    if (value) out = setConfigOptionValue(out, name, value);
  }
  return out;
}
