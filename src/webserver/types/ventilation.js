// Ventilation card: mode select plus optional speed, readings, and filter controls.
var VENTILATION_CARD_METADATA = {
  entity: {
    label: "Entity",
    idSuffix: "entity",
    placeholder: "e.g. select.erv_fan_mode",
    domains: function () { return cardContractDomains("ventilation"); },
    bindName: "entity",
    rerender: true,
    requiredMessage: "Choose the select or fan entity that controls the unit's mode.",
  },
  preview: {
    badge: "fan",
  },
};

function ventilationEntityOptionField(panel, b, helpers, labelText, idSuffix, domains, getter, setter) {
  var field = document.createElement("div");
  field.className = "sp-field";
  var id = helpers.idPrefix + idSuffix;
  field.appendChild(helpers.fieldLabel(labelText, id));
  var input = document.createElement("input");
  input.className = "sp-input";
  input.id = id;
  input.value = getter(b);
  attachEntitySuggestions(input, domains);
  function save() {
    setter(b, input.value.trim());
    helpers.saveField("options", b.options);
  }
  input.addEventListener("change", save);
  input.addEventListener("blur", save);
  field.appendChild(input);
  panel.appendChild(field);
  return field;
}

registerButtonType("ventilation", {
  label: function () { return cardContractCardLabel("ventilation"); },
  allowInSubpage: function () { return cardContractAllowInSubpage("ventilation"); },
  hidden: function () { return cardContractHidden("ventilation"); },
  cardMetadata: VENTILATION_CARD_METADATA,
  defaultConfig: function () { return cardContractDefaultConfig("ventilation"); },
  renderSettings: function (panel, b, slot, helpers) {
    helpers.renderCardEntityField(panel, b, helpers, VENTILATION_CARD_METADATA);

    var modesField = document.createElement("div");
    modesField.className = "sp-field";
    var modesId = helpers.idPrefix + "vent-modes";
    modesField.appendChild(helpers.fieldLabel("Visible Modes", modesId));
    var modesInput = document.createElement("input");
    modesInput.className = "sp-input";
    modesInput.id = modesId;
    modesInput.placeholder = "off|min|max|int=Cycle|turbo";
    modesInput.value = ventilationModes(b);
    function saveModes() {
      setVentilationModes(b, modesInput.value.trim());
      helpers.saveField("options", b.options);
    }
    modesInput.addEventListener("change", saveModes);
    modesInput.addEventListener("blur", saveModes);
    modesField.appendChild(modesInput);
    panel.appendChild(modesField);

    ventilationEntityOptionField(panel, b, helpers, "Speed Entity", "vent-speed",
      ["number", "input_number"], ventilationSpeedEntity, setVentilationSpeedEntity);

    var readingsField = document.createElement("div");
    readingsField.className = "sp-field";
    var readingsId = helpers.idPrefix + "vent-readings";
    readingsField.appendChild(helpers.fieldLabel("Readings (one sensor per line, optional =Label)", readingsId));
    var readingsInput = document.createElement("textarea");
    readingsInput.className = "sp-input sp-textarea";
    readingsInput.id = readingsId;
    readingsInput.rows = 4;
    readingsInput.placeholder = "sensor.erv_intake_temperature=Intake";
    readingsInput.value = ventilationReadings(b).split("|").join("\n");
    function saveReadings() {
      var entries = readingsInput.value.split("\n")
        .map(function (line) { return line.trim(); })
        .filter(function (line) { return !!line; })
        .slice(0, 6);
      setVentilationReadings(b, entries.join("|"));
      helpers.saveField("options", b.options);
    }
    readingsInput.addEventListener("change", saveReadings);
    readingsInput.addEventListener("blur", saveReadings);
    readingsField.appendChild(readingsInput);
    panel.appendChild(readingsField);

    ventilationEntityOptionField(panel, b, helpers, "Filter Life Sensor", "vent-filter-sensor",
      ["sensor"], ventilationFilterSensor, setVentilationFilterSensor);
    ventilationEntityOptionField(panel, b, helpers, "Filter Reset Button", "vent-filter-reset",
      ["button", "input_button"], ventilationFilterReset, setVentilationFilterReset);
  },
  renderPreview: function (b, helpers) {
    var label = (b.label && b.label.trim()) || "Ventilation";
    return cardBadgePreview(b, helpers, {
      label: label,
      iconFallback: "Fan",
      badge: VENTILATION_CARD_METADATA.preview.badge,
    });
  },
});
