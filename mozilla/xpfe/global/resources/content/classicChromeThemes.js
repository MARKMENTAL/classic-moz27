/* -*- Mode: Java; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * Version: NPL 1.1/GPL 2.0/LGPL 2.1
 *
 * The contents of this file are subject to the Netscape Public License Version
 * 1.1 (the "License"); you may not use this file except in compliance with
 * the License. You may obtain a copy of the License at
 * http://www.mozilla.org/NPL/
 *
 * Software distributed under the License is distributed on an "AS IS" basis,
 * WITHOUT WARRANTY OF ANY KIND, either express or implied. See the License
 * for the specific language governing rights and limitations under the
 * License.
 *
 * The Original Code is ClassicMoz27 chrome theme code.
 *
 * The Initial Developer of the Original Code is
 * Mark Robillard Jr (MARKMENTAL).
 * Portions created by the Initial Developer are Copyright (C) 2026
 * Mark Robillard Jr (MARKMENTAL). All Rights Reserved.
 *
 * Contributor(s):
 *
 * Alternatively, the contents of this file may be used under the terms of
 * either the GNU General Public License Version 2 or later (the "GPL"), or
 * the GNU Lesser General Public License Version 2.1 or later (the "LGPL"),
 * in which case the provisions of the GPL or the LGPL are applicable instead
 * of those above. If you wish to allow use of your version of this file only
 * under the terms of either the GPL or the LGPL, and not to allow others to
 * use your version of this file under the terms of the NPL, indicate your
 * decision by deleting the provisions above and replace them with the notice
 * and other provisions required by the GPL or the LGPL. If you do not delete
 * the provisions above, a recipient may use your version of this file under
 * the terms of any one of the NPL, the GPL or the LGPL.
 *
 * ***** END LICENSE BLOCK ***** */

if (!window.ClassicChromeTheme) {
var ClassicChromeTheme = {
  PREF_NAME: "browser.chrome.classic.preset",
  SKIN_PREF: "general.skins.selectedSkin",
  NATIVE_SCROLLBAR_PREF: "browser.chrome.classic.nativeScrollbarPalette",
  SYSTEM_PRESET: "system",
  CLASSIC_SKIN: "classic/1.0",
  MODERN_SKIN: "modern/1.0",
  NAVIGATOR_PACKAGE: "navigator",
  _nativeScrollbarPaletteValue: null,
  modernScrollbarPalette: {
    face: "#b1bbc5",
    alt: "#9ca2aa",
    text: "#000000",
    light: "#e4ebf2",
    highlight: "#c3cad2",
    dark: "#8f9dad",
    shadow: "#a4afbb",
    accent: "#9ca8b4",
    accentText: "#000000"
  },

  // Each preset is defined by three Mozilla-oriented source colors:
  //   threeDFace - the base 3-D object/button/window face color
  //   primary    - the base workspace/canvas background color
  //   accent     - the selection and active-chrome highlight color
  presets: [
    { id: "motif-classic", name: "Motif Classic", threeDFace: "#b8b8b8", primary: "#000000", accent: "#669999" },
    { id: "slate", name: "Slate", threeDFace: "#9aa3ad", primary: "#000000", accent: "#445566" },
    { id: "midnight", name: "Midnight", threeDFace: "#2b3242", primary: "#000000", accent: "#2f4f82" },
    { id: "sand", name: "Sand", threeDFace: "#d8c9a8", primary: "#000000", accent: "#c9a66b" },
    { id: "sunset-brass", name: "Sunset Brass", threeDFace: "#6b5444", primary: "#000000", accent: "#a85a2e" },
    { id: "mono", name: "Mono", threeDFace: "#b0b0b0", primary: "#000000", accent: "#202020" },
    { id: "solaris-crimson", name: "Solaris Crimson", threeDFace: "#aeb2c3", primary: "#574c8f", accent: "#b24d7a" },
    { id: "solaris-9-10", name: "Solaris 9/10", threeDFace: "#b8b8c2", primary: "#3a364f", accent: "#5f5997" },
    { id: "hp-ux-vue", name: "HP-UX VUE", threeDFace: "#4992a7", primary: "#244f5c", accent: "#eda870" },
    { id: "hp-ux-cde", name: "HP-UX CDE", threeDFace: "#8f9aa3", primary: "#3f4a54", accent: "#eda870" },
    { id: "aixwindows", name: "AIXwindows", threeDFace: "#aeb2b8", primary: "#2f5966", accent: "#5b7fa3" },
    { id: "sgi-irix-indigo-magic", name: "SGI IRIX Indigo Magic", threeDFace: "#6f8296", primary: "#2f4558", accent: "#d9a441" },
    { id: "dark", name: "Dark", threeDFace: "#666666", primary: "#1c1c1c", accent: "#268bd2" },
    { id: "light", name: "Light", threeDFace: "#666666", primary: "#d0d0d0", accent: "#268bd2" },
    { id: "solarized-dark", name: "Solarized Dark", threeDFace: "#073642", primary: "#002b36", accent: "#268bd2" },
    { id: "solarized-light", name: "Solarized Light", threeDFace: "#eee8d5", primary: "#fdf6e3", accent: "#268bd2" },
    { id: "dracula", name: "Dracula", threeDFace: "#6272a4", primary: "#282a36", accent: "#bd93f9" },
    { id: "gruvbox-dark", name: "Gruvbox Dark", threeDFace: "#928374", primary: "#282828", accent: "#458588" },
    { id: "gruvbox-light", name: "Gruvbox Light", threeDFace: "#7c6f64", primary: "#fbf1c7", accent: "#458588" },
    { id: "nord", name: "Nord", threeDFace: "#4c566a", primary: "#2e3440", accent: "#81a1c1" },
    { id: "monokai", name: "Monokai", threeDFace: "#75715e", primary: "#272822", accent: "#66d9ef" },
    { id: "tokyo-night", name: "Tokyo Night", threeDFace: "#414868", primary: "#1a1b26", accent: "#7aa2f7" },
    { id: "one-dark", name: "One Dark", threeDFace: "#5c6370", primary: "#282c34", accent: "#61afef" },
    { id: "cyberpunk-2077", name: "Cyberpunk 2077", threeDFace: "#333333", primary: "#0d0d0d", accent: "#00b8ff" },
    { id: "cyan-on-black", name: "Cyan on Black", threeDFace: "#666666", primary: "#000000", accent: "#00ffff" },
    { id: "red-on-black", name: "Red on Black", threeDFace: "#666666", primary: "#000000", accent: "#ff0000" },
    { id: "lime-green-on-black", name: "Lime Green on Black", threeDFace: "#666666", primary: "#000000", accent: "#00ff00" },
    { id: "chartreuse-on-black", name: "Chartreuse on Black", threeDFace: "#666666", primary: "#000000", accent: "#7fff00" },
    { id: "amber-on-black", name: "Amber on Black", threeDFace: "#666666", primary: "#000000", accent: "#ffbf00" },
    { id: "blueberry-on-black", name: "Blueberry on Black", threeDFace: "#37474f", primary: "#000000", accent: "#8ec5fc" },
    { id: "spring-blossom", name: "Spring Blossom", threeDFace: "#558b2f", primary: "#2d5016", accent: "#ffb7c5" },
    { id: "summer-sunset", name: "Summer Sunset", threeDFace: "#424242", primary: "#1a1a2e", accent: "#d81b60" },
    { id: "autumn-forest", name: "Autumn Forest", threeDFace: "#6d4c41", primary: "#3e2723", accent: "#5d4037" },
    { id: "winter-frost", name: "Winter Frost", threeDFace: "#283593", primary: "#1a237e", accent: "#00acc1" },
    { id: "stormy-night", name: "Stormy Night", threeDFace: "#455a64", primary: "#263238", accent: "#607d8b" },
    { id: "sunny-day", name: "Sunny Day", threeDFace: "#558b2f", primary: "#33691e", accent: "#00897b" },
    { id: "foggy-morning", name: "Foggy Morning", threeDFace: "#607d8b", primary: "#455a64", accent: "#90a4ae" },
    { id: "lavender-purple-on-black", name: "Lavender Purple on Black", threeDFace: "#4b0082", primary: "#000000", accent: "#c8a2c8" },
    { id: "d70a53-on-black", name: "#d70a53 on Black", threeDFace: "#550022", primary: "#000000", accent: "#d70a53" },
    { id: "gold-on-black", name: "Gold on Black", threeDFace: "#554400", primary: "#000000", accent: "#ffd700" },
    { id: "rose-gold-on-black", name: "Rose Gold on Black", threeDFace: "#552233", primary: "#000000", accent: "#e0bfb8" },
    { id: "ibm-vga", name: "IBM VGA", threeDFace: "#555555", primary: "#000000", accent: "#0000aa" },
    { id: "miku-nt", name: "Miku NT", threeDFace: "#3a3a3a", primary: "#1a1a1a", accent: "#338296" },
    { id: "eva-unit-00-prototype", name: "Eva Unit-00 (Prototype)", threeDFace: "#5c4520", primary: "#2a1a05", accent: "#ffc24a" },
    { id: "eva-unit-00-rei", name: "Eva Unit-00 (Rei)", threeDFace: "#3d4f63", primary: "#0a1526", accent: "#b7dcff" },
    { id: "eva-unit-01-shinji", name: "Eva Unit-01 (Shinji)", threeDFace: "#4a3b63", primary: "#241030", accent: "#8aff5c" },
    { id: "eva-unit-02-asuka", name: "Eva Unit-02 (Asuka)", threeDFace: "#5c2a2a", primary: "#350808", accent: "#ff8c42" },
    { id: "strange-red", name: "Strange Red", threeDFace: "#2a1515", primary: "#090404", accent: "#ca6a6a" },
    { id: "burgundy-on-black", name: "Burgundy on Black", threeDFace: "#300008", primary: "#000000", accent: "#900020" },
    { id: "win95-teal", name: "Win95 Teal", threeDFace: "#555555", primary: "#000000", accent: "#008080" },
    { id: "classicmoz27", name: "ClassicMoz27", threeDFace: "#c7ced6", primary: "#10263b", accent: "#1f5f99" },
    { id: "cyber-moziku", name: "Cyber Moziku", threeDFace: "#338296", primary: "#12212b", accent: "#e43d82" },
    { id: "cm27-terminal", name: "CM/27 Terminal", threeDFace: "#16323b", primary: "#081419", accent: "#e43d82" },
    { id: "beos-tracker", name: "BeOS Tracker", threeDFace: "#c8c8c8", primary: "#1d5f8a", accent: "#f3c737" },
    { id: "nextstep", name: "NeXTSTEP", threeDFace: "#b8b8b8", primary: "#2b2b2b", accent: "#595959" },
    { id: "amiga-workbench", name: "Amiga Workbench", threeDFace: "#b0b0b0", primary: "#003c7a", accent: "#0055aa" }
  ],

  _prefService: function() {
    var service = Components.classes["@mozilla.org/preferences-service;1"]
                             .getService(Components.interfaces.nsIPrefService);
    return service.getBranch(null);
  },

  getPreset: function(aID) {
    for (var i = 0; i < this.presets.length; ++i) {
      if (this.presets[i].id == aID)
        return this.presets[i];
    }
    return null;
  },

  getSelectedPresetID: function() {
    var id = this.SYSTEM_PRESET;
    try {
      id = this._prefService().getCharPref(this.PREF_NAME);
    } catch (e) {
    }
    if (id != this.SYSTEM_PRESET && !this.getPreset(id))
      id = this.SYSTEM_PRESET;
    return id;
  },

  setSelectedPresetID: function(aID) {
    if (aID != this.SYSTEM_PRESET && !this.getPreset(aID))
      aID = this.SYSTEM_PRESET;
    this._prefService().setCharPref(this.PREF_NAME, aID);
    return aID;
  },

  isClassicRuntimeSelected: function() {
    try {
      var registry = Components.classes["@mozilla.org/chrome/chrome-registry;1"]
                               .getService(Components.interfaces.nsIChromeRegistry);
      if (registry.isSkinSelectedForPackage(this.MODERN_SKIN,
                                            this.NAVIGATOR_PACKAGE, true))
        return false;
      return registry.isSkinSelectedForPackage(this.CLASSIC_SKIN,
                                               this.NAVIGATOR_PACKAGE, true);
    } catch (e) {
      return false;
    }
  },

  isModernRuntimeSelected: function() {
    try {
      var registry = Components.classes["@mozilla.org/chrome/chrome-registry;1"]
                               .getService(Components.interfaces.nsIChromeRegistry);
      return registry.isSkinSelectedForPackage(this.MODERN_SKIN,
                                               this.NAVIGATOR_PACKAGE, true);
    } catch (e) {
      return false;
    }
  },

  isClassicSelected: function() {
    var skin = this.CLASSIC_SKIN;
    try {
      skin = this._prefService().getCharPref(this.SKIN_PREF);
    } catch (e) {
    }
    if (skin != this.CLASSIC_SKIN)
      return false;
    return this.isClassicRuntimeSelected();
  },

  _serializeNativeScrollbarPalette: function(aMode, aPalette) {
    return aMode + "|" + [aPalette.face, aPalette.alt, aPalette.text,
                          aPalette.light, aPalette.highlight, aPalette.dark,
                          aPalette.shadow, aPalette.accent,
                          aPalette.accentText].join("|");
  },

  _setNativeScrollbarPalette: function(aValue) {
    if (this._nativeScrollbarPaletteValue == aValue)
      return;
    this._nativeScrollbarPaletteValue = aValue;
    try {
      this._prefService().setCharPref(this.NATIVE_SCROLLBAR_PREF, aValue);
    } catch (e) {
    }
  },

  _syncNativeScrollbarPalette: function() {
    var value = "";
    if (this.isClassicSelected()) {
      var id = this.getSelectedPresetID();
      if (id == this.SYSTEM_PRESET) {
        value = "system";
      } else {
        var preset = this.getPreset(id);
        if (preset) {
          value = this._serializeNativeScrollbarPalette(
            "classic", this.derivePalette(preset));
        }
      }
    } else if (this.isModernRuntimeSelected()) {
      value = this._serializeNativeScrollbarPalette(
        "modern", this.modernScrollbarPalette);
    }
    this._setNativeScrollbarPalette(value);
  },

  _hexToRGB: function(aHex) {
    var hex = aHex.charAt(0) == "#" ? aHex.substring(1) : aHex;
    return [parseInt(hex.substring(0, 2), 16),
            parseInt(hex.substring(2, 4), 16),
            parseInt(hex.substring(4, 6), 16)];
  },

  _toHex: function(aRGB) {
    var result = "#";
    for (var i = 0; i < 3; ++i) {
      var part = Math.round(aRGB[i]).toString(16);
      result += part.length == 1 ? "0" + part : part;
    }
    return result;
  },

  _mix: function(aA, aB, aAmount) {
    return [Math.round(aA[0] + (aB[0] - aA[0]) * aAmount),
            Math.round(aA[1] + (aB[1] - aA[1]) * aAmount),
            Math.round(aA[2] + (aB[2] - aA[2]) * aAmount)];
  },

  _linearChannel: function(aValue) {
    var c = aValue / 255;
    return c <= 0.03928 ? c / 12.92 : Math.pow((c + 0.055) / 1.055, 2.4);
  },

  _luminance: function(aRGB) {
    return 0.2126 * this._linearChannel(aRGB[0]) +
           0.7152 * this._linearChannel(aRGB[1]) +
           0.0722 * this._linearChannel(aRGB[2]);
  },

  _contrastText: function(aRGB) {
    var luminance = this._luminance(aRGB);
    var blackContrast = (luminance + 0.05) / 0.05;
    var whiteContrast = 1.05 / (luminance + 0.05);
    return blackContrast >= whiteContrast ? [0, 0, 0] : [255, 255, 255];
  },

  derivePalette: function(aPreset) {
    var face = this._hexToRGB(aPreset.threeDFace);
    var primary = this._hexToRGB(aPreset.primary);
    var accent = this._hexToRGB(aPreset.accent);
    var black = [0, 0, 0];
    var white = [255, 255, 255];
    var text = this._contrastText(face);
    var alt = this._mix(face, primary, 0.12);
    var altText = this._contrastText(alt);
    var field = this._mix(face, primary, 0.20);
    var fieldText = this._contrastText(field);
    var hover = this._mix(face, accent, 0.30);
    var accentHover = this._mix(accent, white, 0.18);
    var accentPressed = this._mix(accent, black, 0.18);

    return {
      face: this._toHex(face),
      primary: this._toHex(primary),
      accent: this._toHex(accent),
      text: this._toHex(text),
      primaryText: this._toHex(this._contrastText(primary)),
      alt: this._toHex(alt),
      altText: this._toHex(altText),
      field: this._toHex(field),
      fieldText: this._toHex(fieldText),
      hover: this._toHex(hover),
      hoverText: this._toHex(this._contrastText(hover)),
      accentText: this._toHex(this._contrastText(accent)),
      accentHover: this._toHex(accentHover),
      accentHoverText: this._toHex(this._contrastText(accentHover)),
      accentPressed: this._toHex(accentPressed),
      accentPressedText: this._toHex(this._contrastText(accentPressed)),
      disabled: this._toHex(this._mix(text, face, 0.45)),
      highlight: this._toHex(this._mix(face, white, 0.55)),
      light: this._toHex(this._mix(face, white, 0.25)),
      shadow: this._toHex(this._mix(face, black, 0.35)),
      dark: this._toHex(this._mix(face, black, 0.60))
    };
  },

  buildCSS: function(aPreset) {
    var p = this.derivePalette(aPreset);
    function rule(aSelector, aDeclarations) {
      return aSelector + " {\n  " + aDeclarations.join("\n  ") + "\n}\n";
    }

    var css = "";
    css += "@namespace url(\"http://www.mozilla.org/keymaster/gatekeeper/there.is.only.xul\");\n";
    css += "@namespace html url(\"http://www.w3.org/1999/xhtml\");\n";
    css += "/* ClassicMoz27 Classic chrome theme: " + aPreset.id + " */\n";

    css += rule("window, dialog, wizard, page", [
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;"
    ]);
    css += rule("dialogheader", [
      "-moz-appearance: none !important;",
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;",
      "border-color: " + p.accentPressed + " !important;"
    ]);
    css += rule(".header-large", [
      "background-color: " + p.field + " !important;",
      "color: " + p.fieldText + " !important;",
      "border-color: " + p.shadow + " !important;"
    ]);
    css += rule("groupbox", [
      "-moz-appearance: none !important;",
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;",
      "-moz-border-top-colors: " + p.shadow + " " + p.highlight + " !important;",
      "-moz-border-right-colors: " + p.highlight + " " + p.shadow + " !important;",
      "-moz-border-bottom-colors: " + p.highlight + " " + p.shadow + " !important;",
      "-moz-border-left-colors: " + p.shadow + " " + p.highlight + " !important;"
    ]);
    css += rule("caption", [
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;"
    ]);
    css += rule("label, description", [
      "color: inherit !important;"
    ]);
    css += rule("checkbox, radio", [
      "-moz-appearance: none !important;",
      "background-color: transparent !important;",
      "color: " + p.text + " !important;"
    ]);
    css += rule("checkbox[disabled=\"true\"], radio[disabled=\"true\"]", [
      "color: " + p.disabled + " !important;"
    ]);
    css += rule(".checkbox-check, .radio-check-box1, .listcell-check", [
      "-moz-appearance: none !important;",
      "background-color: " + p.field + " !important;",
      "border-top-color: " + p.shadow + " !important;",
      "border-right-color: " + p.highlight + " !important;",
      "border-bottom-color: " + p.highlight + " !important;",
      "border-left-color: " + p.shadow + " !important;"
    ]);
    css += rule("checkbox:hover:active > .checkbox-check, radio:hover:active > .radio-check-box1", [
      "background-color: " + p.alt + " !important;"
    ]);
    css += rule("checkbox:focus > .checkbox-label-box, radio:focus > .radio-label-box", [
      "border-color: " + p.accent + " !important;"
    ]);
    css += rule("listbox", [
      "-moz-appearance: none !important;",
      "background-color: " + p.field + " !important;",
      "color: " + p.fieldText + " !important;",
      "border-color: " + p.shadow + " !important;"
    ]);
    css += rule("listitem", [
      "background-color: transparent !important;",
      "color: " + p.fieldText + " !important;"
    ]);
    css += rule("listitem[selected=\"true\"]", [
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;"
    ]);
    css += rule("tree", [
      "-moz-appearance: none !important;",
      "background-color: " + p.field + " !important;",
      "color: " + p.fieldText + " !important;",
      "border-color: " + p.shadow + " !important;"
    ]);
    css += rule("progressmeter", [
      "-moz-appearance: none !important;",
      "background-color: " + p.alt + " !important;",
      "color: " + p.accent + " !important;",
      "-moz-border-top-colors: " + p.shadow + " " + p.face + " !important;",
      "-moz-border-right-colors: " + p.highlight + " " + p.face + " !important;",
      "-moz-border-bottom-colors: " + p.highlight + " " + p.face + " !important;",
      "-moz-border-left-colors: " + p.shadow + " " + p.face + " !important;"
    ]);
    css += rule(".progress-bar", [
      "-moz-appearance: none !important;",
      "background-color: " + p.accent + " !important;"
    ]);
    css += rule(".progress-remainder", [
      "background-color: " + p.field + " !important;"
    ]);
    css += rule(".dialog-button-box, .dialog-button", [
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;"
    ]);
    css += rule("toolbox", [
      "-moz-appearance: none !important;",
      "background-color: " + p.alt + " !important;",
      "color: " + p.altText + " !important;",
      "border-color: " + p.dark + " !important;"
    ]);
    css += rule("toolbar, menubar", [
      "-moz-appearance: none !important;",
      "background-color: " + p.alt + " !important;",
      "color: " + p.altText + " !important;",
      "border-color: " + p.shadow + " !important;"
    ]);
    css += rule("menubar > menu", [
      "-moz-appearance: none !important;",
      "color: " + p.altText + " !important;"
    ]);
    css += rule("menubar > menu[_moz-menuactive=\"true\"], menubar > menu[open=\"true\"]", [
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;",
      "border-color: " + p.accentPressed + " !important;"
    ]);
    css += rule(".toolbar-holder, toolbargrippy, .collapsed-tray-spacer", [
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;",
      "border-color: " + p.shadow + " !important;"
    ]);
    css += rule("toolbargrippy:hover", [
      "background-color: " + p.hover + " !important;",
      "color: " + p.hoverText + " !important;"
    ]);
    css += rule("toolbarseparator", [
      "border-left-color: " + p.shadow + " !important;",
      "border-right-color: " + p.highlight + " !important;"
    ]);

    css += rule("button", [
      "-moz-appearance: none !important;",
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;",
      "-moz-border-top-colors: transparent " + p.highlight + " " + p.light + " !important;",
      "-moz-border-right-colors: transparent " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-bottom-colors: transparent " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-left-colors: transparent " + p.highlight + " " + p.light + " !important;"
    ]);
    css += rule("button:hover", [
      "background-color: " + p.hover + " !important;",
      "color: " + p.hoverText + " !important;"
    ]);
    css += rule("button:hover:active, button[open=\"true\"], button[checked=\"true\"]", [
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;",
      "-moz-border-top-colors: transparent " + p.shadow + " " + p.dark + " !important;",
      "-moz-border-right-colors: transparent " + p.light + " " + p.highlight + " !important;",
      "-moz-border-bottom-colors: transparent " + p.light + " " + p.highlight + " !important;",
      "-moz-border-left-colors: transparent " + p.shadow + " " + p.dark + " !important;"
    ]);
    css += rule("button[disabled=\"true\"]", [
      "color: " + p.disabled + " !important;"
    ]);

    css += rule("toolbarbutton", [
      "-moz-appearance: none !important;",
      "background-color: transparent !important;",
      "color: " + p.altText + " !important;"
    ]);
    css += rule("toolbarbutton:hover, toolbarbutton[buttonover=\"true\"]", [
      "background-color: " + p.hover + " !important;",
      "color: " + p.hoverText + " !important;",
      "-moz-border-top-colors: " + p.dark + " " + p.highlight + " !important;",
      "-moz-border-right-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-bottom-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-left-colors: " + p.dark + " " + p.highlight + " !important;"
    ]);
    css += rule("toolbarbutton:hover:active, toolbarbutton[open=\"true\"], toolbarbutton[checked=\"true\"]", [
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;",
      "-moz-border-top-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-right-colors: " + p.dark + " " + p.highlight + " !important;",
      "-moz-border-bottom-colors: " + p.dark + " " + p.highlight + " !important;",
      "-moz-border-left-colors: " + p.dark + " " + p.shadow + " !important;"
    ]);
    css += rule("toolbarbutton[disabled=\"true\"], toolbarbutton[disabled=\"true\"]:hover, toolbarbutton[disabled=\"true\"]:hover:active", [
      "color: " + p.disabled + " !important;"
    ]);

    css += rule("menupopup, popup", [
      "-moz-appearance: none !important;",
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;",
      "-moz-border-top-colors: " + p.light + " " + p.highlight + " !important;",
      "-moz-border-right-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-bottom-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-left-colors: " + p.light + " " + p.highlight + " !important;"
    ]);
    css += rule("menu, menuitem", [
      "-moz-appearance: none !important;",
      "color: " + p.text + " !important;"
    ]);
    css += rule("menupopup > menu[_moz-menuactive=\"true\"], menupopup > menuitem[_moz-menuactive=\"true\"], popup > menu[_moz-menuactive=\"true\"], popup > menuitem[_moz-menuactive=\"true\"]", [
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;"
    ]);
    css += rule("menu[disabled=\"true\"], menuitem[disabled=\"true\"], menu[_moz-menuactive=\"true\"][disabled=\"true\"], menuitem[_moz-menuactive=\"true\"][disabled=\"true\"]", [
      "color: " + p.disabled + " !important;"
    ]);
    css += rule("menuseparator", [
      "border-top-color: " + p.shadow + " !important;",
      "border-bottom-color: " + p.highlight + " !important;"
    ]);

    css += rule("textbox", [
      "-moz-appearance: none !important;",
      "background-color: " + p.field + " !important;",
      "color: " + p.fieldText + " !important;",
      "-moz-border-top-colors: " + p.shadow + " " + p.dark + " !important;",
      "-moz-border-right-colors: " + p.highlight + " " + p.light + " !important;",
      "-moz-border-bottom-colors: " + p.highlight + " " + p.light + " !important;",
      "-moz-border-left-colors: " + p.shadow + " " + p.dark + " !important;"
    ]);
    css += rule("html|*.textbox-input, html|*.textbox-textarea, html|*.menulist-editable-input", [
      "-moz-appearance: none !important;",
      "background-color: " + p.field + " !important;",
      "color: " + p.fieldText + " !important;",
      "border: none !important;"
    ]);
    css += rule("textbox[readonly=\"true\"], textbox[disabled=\"true\"]", [
      "background-color: " + p.alt + " !important;",
      "color: " + p.disabled + " !important;"
    ]);
    css += rule(".autocomplete-textbox-container", [
      "-moz-appearance: none !important;",
      "background-color: " + p.field + " !important;",
      "color: " + p.fieldText + " !important;",
      "-moz-border-top-colors: " + p.shadow + " " + p.dark + " !important;",
      "-moz-border-right-colors: " + p.highlight + " " + p.light + " !important;",
      "-moz-border-bottom-colors: " + p.highlight + " " + p.light + " !important;",
      "-moz-border-left-colors: " + p.shadow + " " + p.dark + " !important;"
    ]);
    css += rule(".autocomplete-history-dropmarker", [
      "-moz-appearance: none !important;",
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;",
      "-moz-border-top-colors: " + p.light + " " + p.highlight + " !important;",
      "-moz-border-right-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-bottom-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-left-colors: " + p.light + " " + p.highlight + " !important;"
    ]);
    css += rule(".autocomplete-history-dropmarker:hover", [
      "background-color: " + p.hover + " !important;",
      "color: " + p.hoverText + " !important;"
    ]);
    css += rule(".autocomplete-history-dropmarker[open=\"true\"]", [
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;",
      "-moz-border-top-colors: " + p.shadow + " " + p.accentPressed + " !important;",
      "-moz-border-right-colors: " + p.highlight + " " + p.accentHover + " !important;",
      "-moz-border-bottom-colors: " + p.highlight + " " + p.accentHover + " !important;",
      "-moz-border-left-colors: " + p.shadow + " " + p.accentPressed + " !important;"
    ]);
    css += rule(".autocomplete-history-popup", [
      "-moz-appearance: none !important;",
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;",
      "border-color: " + p.dark + " !important;"
    ]);
    css += rule(".autocomplete-treebody:-moz-tree-cell-text", [
      "color: " + p.text + " !important;"
    ]);
    css += rule(".autocomplete-treebody:-moz-tree-row(menuactive)", [
      "background-color: " + p.accent + " !important;"
    ]);
    css += rule(".autocomplete-treebody:-moz-tree-cell-text(menuactive)", [
      "color: " + p.accentText + " !important;"
    ]);

    css += rule("menulist", [
      "-moz-appearance: none !important;",
      "background-color: " + p.field + " !important;",
      "color: " + p.fieldText + " !important;",
      "-moz-border-top-colors: " + p.shadow + " " + p.dark + " !important;",
      "-moz-border-right-colors: " + p.highlight + " " + p.light + " !important;",
      "-moz-border-bottom-colors: " + p.highlight + " " + p.light + " !important;",
      "-moz-border-left-colors: " + p.shadow + " " + p.dark + " !important;"
    ]);
    css += rule("menulist > .menulist-dropmarker", [
      "-moz-appearance: none !important;",
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;",
      "-moz-border-top-colors: " + p.light + " " + p.highlight + " !important;",
      "-moz-border-right-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-bottom-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-left-colors: " + p.light + " " + p.highlight + " !important;"
    ]);
    css += rule("menulist:focus > .menulist-label-box", [
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;",
      "border-color: " + p.accentPressed + " !important;"
    ]);

    css += rule("statusbar", [
      "-moz-appearance: none !important;",
      "background-color: " + p.alt + " !important;",
      "color: " + p.altText + " !important;",
      "border-top-color: " + p.light + " !important;",
      "border-left-color: " + p.shadow + " !important;",
      "border-right-color: " + p.highlight + " !important;",
      "border-bottom-color: " + p.highlight + " !important;"
    ]);
    css += rule("statusbarpanel", [
      "-moz-appearance: none !important;",
      "background-color: " + p.alt + " !important;",
      "color: " + p.altText + " !important;",
      "border-left-color: " + p.highlight + " !important;",
      "border-top-color: " + p.highlight + " !important;",
      "border-right-color: " + p.shadow + " !important;",
      "border-bottom-color: " + p.shadow + " !important;"
    ]);
    css += rule("#statusbar-icon, progressmeter", [
      "-moz-appearance: none !important;",
      "background-color: " + p.field + " !important;",
      "border-color: " + p.shadow + " !important;",
      "color: " + p.accent + " !important;"
    ]);

    css += rule("tab", [
      "-moz-appearance: none !important;",
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;",
      "border-color: " + p.shadow + " !important;"
    ]);
    css += rule("tab[selected=\"true\"]", [
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;"
    ]);
    css += rule("tabpanels", [
      "-moz-appearance: none !important;",
      "background-color: " + p.alt + " !important;",
      "color: " + p.altText + " !important;",
      "border-color: " + p.shadow + " !important;"
    ]);

    css += rule("#sidebar-box", [
      "background-color: " + p.primary + " !important;",
      "color: " + p.primaryText + " !important;",
      "border-color: " + p.shadow + " !important;"
    ]);
    css += rule(".sidebarheader-main", [
      "-moz-appearance: none !important;",
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;",
      "border-color: " + p.accentPressed + " !important;"
    ]);
    css += rule(".box-texttab", [
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;"
    ]);
    css += rule(".box-texttab[selected=\"true\"]", [
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;"
    ]);
    css += rule(".loadarea, .sidebar-iframe-no-panels", [
      "background-color: " + p.field + " !important;",
      "color: " + p.fieldText + " !important;"
    ]);

    css += rule("treechildren", [
      "background-color: " + p.field + " !important;",
      "color: " + p.fieldText + " !important;"
    ]);
    css += rule("treechildren:-moz-tree-row(selected)", [
      "background-color: " + p.accent + " !important;"
    ]);
    css += rule("treechildren:-moz-tree-cell-text(selected)", [
      "color: " + p.accentText + " !important;"
    ]);
    css += rule("treecol, treecolpicker", [
      "-moz-appearance: none !important;",
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;",
      "border-color: " + p.shadow + " !important;"
    ]);

    css += rule("splitter", [
      "background-color: " + p.face + " !important;",
      "-moz-border-top-colors: " + p.highlight + " " + p.light + " !important;",
      "-moz-border-right-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-bottom-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-left-colors: " + p.highlight + " " + p.light + " !important;"
    ]);
    css += rule("splitter[orient=\"vertical\"]", [
      "-moz-border-top-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-right-colors: " + p.light + " " + p.highlight + " !important;",
      "-moz-border-bottom-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-left-colors: " + p.light + " " + p.highlight + " !important;"
    ]);
    css += rule("grippy", [
      "border-top-color: " + p.shadow + " !important;",
      "border-bottom-color: " + p.shadow + " !important;"
    ]);
    css += rule("splitter[orient=\"vertical\"] > grippy", [
      "border-left-color: " + p.shadow + " !important;",
      "border-right-color: " + p.shadow + " !important;"
    ]);
    css += rule("grippy:hover", [
      "background-color: " + p.hover + " !important;"
    ]);
    css += rule("colorpicker[type=\"button\"]", [
      "-moz-appearance: none !important;",
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;",
      "-moz-border-top-colors: " + p.light + " " + p.highlight + " !important;",
      "-moz-border-right-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-bottom-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-left-colors: " + p.light + " " + p.highlight + " !important;"
    ]);
    css += rule("colorpicker[type=\"button\"]:focus, colorpicker[type=\"button\"][open=\"true\"]", [
      "background-color: " + p.hover + " !important;",
      "color: " + p.hoverText + " !important;"
    ]);
    css += rule(".colorpickertile", [
      "border-left-color: " + p.shadow + " !important;",
      "border-top-color: " + p.shadow + " !important;",
      "border-right-color: " + p.highlight + " !important;",
      "border-bottom-color: " + p.highlight + " !important;"
    ]);
    css += rule(".autocomplete-search-box", [
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;",
      "border-top-color: " + p.shadow + " !important;"
    ]);
    css += rule(".autocomplete-search-engine[menuactive=\"true\"]", [
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;"
    ]);
    css += rule(".autocomplete-treebody:-moz-tree-cell-text(comment)", [
      "color: " + p.disabled + " !important;"
    ]);
    css += rule(".iframe-panel", [
      "border-left-color: " + p.highlight + " !important;",
      "border-bottom-color: " + p.shadow + " !important;",
      "border-right-color: " + p.shadow + " !important;"
    ]);
    css += rule("#content", [
      "border-top-color: " + p.dark + " !important;",
      "border-bottom-color: " + p.light + " !important;",
      "-moz-border-left-colors: " + p.shadow + " " + p.dark + " !important;"
    ]);
    css += rule(".tabs-left, .tabs-right", [
      "-moz-border-bottom-colors: " + p.highlight + " " + p.light + " !important;"
    ]);

    css += this._buildScrollbarCSS(aPreset, "", rule);
    css += this._buildHTMLFormCSS(aPreset, "html|");
    css += rule("tooltip", [
      "-moz-appearance: none !important;",
      "background-color: " + p.primary + " !important;",
      "color: " + p.primaryText + " !important;",
      "border-color: " + p.accent + " !important;"
    ]);

    return css;
  },

  _buildScrollbarCSS: function(aPreset, aPrefix, aRule) {
    var p = this.derivePalette(aPreset);
    var s = aPrefix || "";
    var css = "";
    css += aRule(s + "scrollbar", [
      "-moz-appearance: none !important;",
      "background-color: " + p.alt + " !important;",
      "background-image: none !important;",
      "border-color: " + p.shadow + " !important;"
    ]);
    css += aRule(s + "slider", [
      "background-color: " + p.alt + " !important;",
      "background-image: none !important;"
    ]);
    css += aRule(s + "thumb", [
      "-moz-appearance: none !important;",
      "background-color: " + p.face + " !important;",
      "border-style: solid !important;",
      "border-width: 2px !important;",
      "-moz-border-top-colors: " + p.light + " " + p.highlight + " !important;",
      "-moz-border-right-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-bottom-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-left-colors: " + p.light + " " + p.highlight + " !important;"
    ]);
    css += aRule(s + "thumb:hover", [
      "background-color: " + p.hover + " !important;"
    ]);
    css += aRule(s + "thumb:active", [
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;"
    ]);
    css += aRule(s + "gripper", [
      "-moz-appearance: none !important;",
      "background-color: transparent !important;"
    ]);
    css += aRule(s + "scrollbarbutton", [
      "-moz-appearance: none !important;",
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;",
      "-moz-border-top-colors: " + p.light + " " + p.highlight + " !important;",
      "-moz-border-right-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-bottom-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-left-colors: " + p.light + " " + p.highlight + " !important;"
    ]);
    css += aRule(s + "scrollbarbutton:hover", [
      "background-color: " + p.hover + " !important;",
      "color: " + p.hoverText + " !important;"
    ]);
    css += aRule(s + "scrollbarbutton:hover:active", [
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;",
      "-moz-border-top-colors: " + p.shadow + " " + p.accentPressed + " !important;",
      "-moz-border-right-colors: " + p.highlight + " " + p.accentHover + " !important;",
      "-moz-border-bottom-colors: " + p.highlight + " " + p.accentHover + " !important;",
      "-moz-border-left-colors: " + p.shadow + " " + p.accentPressed + " !important;"
    ]);
    return css;
  },

  _buildHTMLFormCSS: function(aPreset, aPrefix) {
    var p = this.derivePalette(aPreset);
    var h = aPrefix || "";
    var i = h + "input";
    var t = h + "textarea";
    var b = h + "button";
    var s = h + "select";
    var o = h + "option";
    var g = h + "optgroup";
    function rule(aSelector, aDeclarations) {
      return aSelector + " {\n  " + aDeclarations.join("\n  ") + "\n}\n";
    }
    var css = "";
    css += rule(i + ", " + t, [
      "-moz-appearance: none !important;",
      "background-color: " + p.field + " !important;",
      "color: " + p.fieldText + " !important;",
      "border-style: solid !important;",
      "border-width: 2px !important;",
      "border-top-color: " + p.shadow + " !important;",
      "border-right-color: " + p.highlight + " !important;",
      "border-bottom-color: " + p.highlight + " !important;",
      "border-left-color: " + p.shadow + " !important;"
    ]);
    css += rule(i + ":focus, " + t + ":focus, " + s + ":focus", [
      "border-color: " + p.accent + " !important;",
      "outline-color: " + p.accent + " !important;"
    ]);
    css += rule(b + ", " + i + "[type=\"button\"], " + i + "[type=\"submit\"], " + i + "[type=\"reset\"]", [
      "-moz-appearance: none !important;",
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;",
      "border-style: solid !important;",
      "border-width: 3px !important;",
      "-moz-border-top-colors: transparent " + p.highlight + " " + p.light + " !important;",
      "-moz-border-right-colors: transparent " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-bottom-colors: transparent " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-left-colors: transparent " + p.highlight + " " + p.light + " !important;"
    ]);
    css += rule(b + ":hover, " + i + "[type=\"button\"]:hover, " + i + "[type=\"submit\"]:hover, " + i + "[type=\"reset\"]:hover", [
      "background-color: " + p.hover + " !important;",
      "color: " + p.hoverText + " !important;"
    ]);
    css += rule(b + ":hover:active, " + i + "[type=\"button\"]:hover:active, " + i + "[type=\"submit\"]:hover:active, " + i + "[type=\"reset\"]:hover:active", [
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;"
    ]);
    css += rule(i + "[type=\"checkbox\"], " + i + "[type=\"radio\"]", [
      "-moz-appearance: none !important;",
      "background-color: " + p.field + " !important;",
      "background-repeat: no-repeat !important;",
      "background-position: center !important;",
      "border-style: solid !important;",
      "border-width: 2px !important;",
      "border-top-color: " + p.shadow + " !important;",
      "border-right-color: " + p.highlight + " !important;",
      "border-bottom-color: " + p.highlight + " !important;",
      "border-left-color: " + p.shadow + " !important;",
      "min-width: 13px !important;",
      "min-height: 13px !important;",
      "width: 13px !important;",
      "height: 13px !important;"
    ]);
    css += rule(i + "[type=\"radio\"]", [
      "-moz-border-radius: 50% !important;"
    ]);
    css += rule(i + "[type=\"checkbox\"]:checked", [
      "background-image: url(\"chrome://forms/skin/cbox-check.gif\") !important;"
    ]);
    css += rule(i + "[type=\"checkbox\"]:checked:disabled", [
      "background-image: url(\"chrome://forms/skin/cbox-check-dis.gif\") !important;"
    ]);
    css += rule(i + "[type=\"radio\"]:checked", [
      "background-image: url(\"chrome://forms/skin/radio-check.gif\") !important;"
    ]);
    css += rule(i + "[type=\"radio\"]:checked:disabled", [
      "background-image: url(\"chrome://forms/skin/radio-check-dis.gif\") !important;"
    ]);
    css += rule(s, [
      "-moz-appearance: none !important;",
      "background-color: " + p.field + " !important;",
      "color: " + p.fieldText + " !important;",
      "border-style: solid !important;",
      "border-width: 2px !important;",
      "border-top-color: " + p.shadow + " !important;",
      "border-right-color: " + p.highlight + " !important;",
      "border-bottom-color: " + p.highlight + " !important;",
      "border-left-color: " + p.shadow + " !important;"
    ]);
    css += rule(s + " > " + i + "[type=\"button\"]", [
      "-moz-appearance: none !important;",
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;",
      "border-style: solid !important;",
      "border-width: 2px !important;",
      "-moz-border-top-colors: " + p.light + " " + p.highlight + " !important;",
      "-moz-border-right-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-bottom-colors: " + p.dark + " " + p.shadow + " !important;",
      "-moz-border-left-colors: " + p.light + " " + p.highlight + " !important;"
    ]);
    css += rule(s + ":hover > " + i + "[type=\"button\"]", [
      "background-color: " + p.hover + " !important;",
      "color: " + p.hoverText + " !important;"
    ]);
    css += rule(s + ":hover:active > " + i + "[type=\"button\"]", [
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;",
      "-moz-border-top-colors: " + p.shadow + " " + p.accentPressed + " !important;",
      "-moz-border-right-colors: " + p.highlight + " " + p.accentHover + " !important;",
      "-moz-border-bottom-colors: " + p.highlight + " " + p.accentHover + " !important;",
      "-moz-border-left-colors: " + p.shadow + " " + p.accentPressed + " !important;"
    ]);
    css += rule(s + ":disabled > " + i + "[type=\"button\"]", [
      "background-color: " + p.alt + " !important;",
      "color: " + p.disabled + " !important;"
    ]);
    css += rule(o + ", " + g, [
      "background-color: " + p.field + " !important;",
      "color: " + p.fieldText + " !important;"
    ]);
    css += rule(o + ":hover, " + o + ":checked", [
      "background-color: " + p.accent + " !important;",
      "color: " + p.accentText + " !important;"
    ]);
    css += rule(o + "[disabled], " + g + "[disabled]", [
      "background-color: " + p.alt + " !important;",
      "color: " + p.disabled + " !important;"
    ]);
    css += rule("*|*:-moz-dropdown-list", [
      "background-color: " + p.field + " !important;",
      "color: " + p.fieldText + " !important;",
      "border-style: solid !important;",
      "border-width: 1px !important;",
      "border-color: " + p.dark + " !important;"
    ]);
    var f = i + "[type=\"file\"]";
    css += rule(f, [
      "background-color: " + p.face + " !important;",
      "color: " + p.text + " !important;",
      "border-top-color: " + p.highlight + " !important;",
      "border-right-color: " + p.dark + " !important;",
      "border-bottom-color: " + p.dark + " !important;",
      "border-left-color: " + p.highlight + " !important;",
      "-moz-border-top-colors: " + p.shadow + " " + p.dark + " !important;",
      "-moz-border-right-colors: " + p.highlight + " " + p.light + " !important;",
      "-moz-border-bottom-colors: " + p.highlight + " " + p.light + " !important;",
      "-moz-border-left-colors: " + p.shadow + " " + p.dark + " !important;"
    ]);
    css += rule(f + ":hover", [
      "background-color: " + p.hover + " !important;",
      "color: " + p.hoverText + " !important;"
    ]);
    css += rule(f + " > " + i + "[type=\"text\"]", [
      "background-color: " + p.field + " !important;",
      "color: " + p.fieldText + " !important;",
      "border-top-color: " + p.shadow + " !important;",
      "border-right-color: " + p.highlight + " !important;",
      "border-bottom-color: " + p.highlight + " !important;",
      "border-left-color: " + p.shadow + " !important;"
    ]);
    css += rule(f + ":disabled > " + i + "[type=\"text\"]", [
      "background-color: " + p.alt + " !important;",
      "color: " + p.disabled + " !important;"
    ]);
    css += rule(i + "[type=\"image\"]", [
      "-moz-appearance: none !important;",
      "background-color: transparent !important;",
      "color: inherit !important;",
      "border-style: none !important;",
      "border-width: 0px !important;"
    ]);
    css += rule(i + ":disabled, " + t + ":disabled, " + s + ":disabled, " + b + ":disabled, " + i + "[type=\"button\"]:disabled, " + i + "[type=\"submit\"]:disabled, " + i + "[type=\"reset\"]:disabled, " + f + ":disabled, " + f + ":disabled:hover", [
      "background-color: " + p.alt + " !important;",
      "color: " + p.disabled + " !important;"
    ]);
    return css;
  },

  buildContentCSS: function(aPreset) {
    function rule(aSelector, aDeclarations) {
      return aSelector + " {\n  " + aDeclarations.join("\n  ") + "\n}\n";
    }
    var css = "@namespace url(\"http://www.w3.org/1999/xhtml\");\n";
    css += "@namespace xul url(\"http://www.mozilla.org/keymaster/gatekeeper/there.is.only.xul\");\n";
    css += "/* ClassicMoz27 Classic page form controls: " + aPreset.id + " */\n";
    css += this._buildHTMLFormCSS(aPreset, "");
    css += this._buildScrollbarCSS(aPreset, "xul|", rule);
    return css;
  },

  _updateStyleText: function(aDocument, aStyle, aCSS) {
    var text = aStyle.firstChild;
    if (text && text.nodeType == 3 && !text.nextSibling) {
      if (text.data != aCSS)
        aStyle.replaceChild(aDocument.createTextNode(aCSS), text);
      return;
    }
    while (aStyle.firstChild)
      aStyle.removeChild(aStyle.firstChild);
    aStyle.appendChild(aDocument.createTextNode(aCSS));
  },

  _applyStyle: function(aWindow, aCSS) {
    if (!aWindow || !aWindow.document)
      return;
    var doc = aWindow.document;
    var style = doc.getElementById("classic-chrome-theme-style");
    if (aCSS === null) {
      if (doc.documentElement &&
          doc.documentElement.getAttribute("classic-chrome-theme") == "true")
        doc.documentElement.removeAttribute("classic-chrome-theme");
      if (style && style.parentNode)
        style.parentNode.removeChild(style);
      return;
    }
    if (doc.documentElement &&
        doc.documentElement.getAttribute("classic-chrome-theme") != "true")
      doc.documentElement.setAttribute("classic-chrome-theme", "true");
    if (!style) {
      style = doc.createElementNS("http://www.w3.org/1999/xhtml", "style");
      style.setAttribute("type", "text/css");
      style.setAttribute("id", "classic-chrome-theme-style");
      style.appendChild(doc.createTextNode(aCSS));
      doc.documentElement.appendChild(style);
      return;
    }
    this._updateStyleText(doc, style, aCSS);
  },

  _getContentWindow: function(aWindow) {
    try {
      if (aWindow._content && aWindow._content.document)
        return aWindow._content;
    } catch (e) {
    }
    try {
      var content = aWindow.document.getElementById("content");
      if (content) {
        if (content.selectedBrowser && content.selectedBrowser.contentWindow)
          return content.selectedBrowser.contentWindow;
        if (content.contentWindow)
          return content.contentWindow;
        if (content.contentDocument && content.contentDocument.defaultView)
          return content.contentDocument.defaultView;
      }
    } catch (e) {
    }
    return null;
  },

  _applyContentStyle: function(aDocument, aCSS) {
    if (!aDocument || !aDocument.documentElement)
      return;
    var style = aDocument.getElementById("classic-chrome-theme-content-style");
    if (aCSS === null) {
      if (aDocument.documentElement.getAttribute("classic-chrome-theme") == "true")
        aDocument.documentElement.removeAttribute("classic-chrome-theme");
      if (style && style.parentNode)
        style.parentNode.removeChild(style);
      return;
    }
    if (aDocument.documentElement.getAttribute("classic-chrome-theme") != "true")
      aDocument.documentElement.setAttribute("classic-chrome-theme", "true");
    if (!style) {
      style = aDocument.createElement("style");
      style.setAttribute("type", "text/css");
      style.setAttribute("id", "classic-chrome-theme-content-style");
      style.appendChild(aDocument.createTextNode(aCSS));
    }
    else {
      this._updateStyleText(aDocument, style, aCSS);
    }
    var parent = aDocument.getElementsByTagName("head")[0] ||
                 aDocument.documentElement;
    if (parent.firstChild != style)
      parent.insertBefore(style, parent.firstChild);
  },

  _applyContentStyles: function(aContentWindow, aCSS, aIncludeFrames) {
    if (!aContentWindow)
      return;
    try {
      this._applyContentStyle(aContentWindow.document, aCSS);
    } catch (e) {
      return;
    }
    if (aIncludeFrames === false)
      return;
    try {
      var frames = aContentWindow.frames;
      for (var i = 0; i < frames.length; ++i)
        this._applyContentStyles(frames[i], aCSS, true);
    } catch (e) {
    }
  },

  applyToWindow: function(aWindow, aIncludeFrames) {
    if (!aWindow || !aWindow.document)
      return;
    var chromeCSS = null;
    var contentCSS = null;
    if (this.isClassicSelected()) {
      var preset = this.getPreset(this.getSelectedPresetID());
      if (preset) {
        chromeCSS = this.buildCSS(preset);
        contentCSS = this.buildContentCSS(preset);
      }
      else {
        chromeCSS = "";
        contentCSS = "";
      }
    }
    this._applyStyle(aWindow, chromeCSS);
    var contentWindow = this._getContentWindow(aWindow);
    if (contentWindow)
      this._applyContentStyles(contentWindow, contentCSS, aIncludeFrames);
    this._syncNativeScrollbarPalette();
  },

  _windows: [],
  _observing: false,

  _observer: {
    observe: function(aSubject, aTopic, aData) {
      if (aTopic != "nsPref:changed")
        return;
      var windows = ClassicChromeTheme._windows.slice(0);
      for (var i = 0; i < windows.length; ++i)
        ClassicChromeTheme._scheduleApplyToWindow(windows[i], true);
    }
  },

  _ensureObservers: function() {
    if (this._observing)
      return;
    try {
      var branch = this._prefService()
                       .QueryInterface(Components.interfaces.nsIPrefBranchInternal);
      branch.addObserver(this.PREF_NAME, this._observer, false);
      branch.addObserver(this.SKIN_PREF, this._observer, false);
      this._observing = true;
    } catch (e) {
      this._observing = false;
    }
  },

  _removeObservers: function() {
    if (!this._observing)
      return;
    try {
      var branch = this._prefService()
                       .QueryInterface(Components.interfaces.nsIPrefBranchInternal);
      branch.removeObserver(this.PREF_NAME, this._observer);
      branch.removeObserver(this.SKIN_PREF, this._observer);
    } catch (e) {
    }
    this._observing = false;
  },

  _scheduleApplyToWindow: function(aWindow, aIncludeFrames) {
    if (!aWindow)
      return;
    if (aIncludeFrames)
      aWindow.__classicChromeThemeApplyFrames = true;
    if (aWindow.__classicChromeThemeApplyPending)
      return;
    aWindow.__classicChromeThemeApplyPending = true;
    try {
      aWindow.__classicChromeThemeApplyTimer = aWindow.setTimeout(function() {
        var includeFrames = aWindow.__classicChromeThemeApplyFrames === true;
        aWindow.__classicChromeThemeApplyTimer = null;
        aWindow.__classicChromeThemeApplyPending = false;
        aWindow.__classicChromeThemeApplyFrames = false;
        ClassicChromeTheme.applyToWindow(aWindow, includeFrames);
      }, 0);
    } catch (e) {
      aWindow.__classicChromeThemeApplyPending = false;
      aWindow.__classicChromeThemeApplyFrames = false;
    }
  },

  _applyContentDocument: function(aDocument) {
    var contentCSS = null;
    if (this.isClassicSelected()) {
      var preset = this.getPreset(this.getSelectedPresetID());
      contentCSS = preset ? this.buildContentCSS(preset) : "";
    }
    this._applyContentStyle(aDocument, contentCSS);
  },

  _makeProgressListener: function(aWindow) {
    return {
      _window: aWindow,
      QueryInterface: function(aIID) {
        if (aIID.equals(Components.interfaces.nsIWebProgressListener) ||
            aIID.equals(Components.interfaces.nsISupportsWeakReference) ||
            aIID.equals(Components.interfaces.nsISupports))
          return this;
        throw Components.results.NS_NOINTERFACE;
      },
      onProgressChange: function() {
      },
      onLocationChange: function() {
        ClassicChromeTheme._scheduleApplyToWindow(this._window);
      },
      onStatusChange: function() {
      },
      onSecurityChange: function() {
      },
      onStateChange: function(aWebProgress, aRequest, aStateFlags, aStatus) {
        var wpl = Components.interfaces.nsIWebProgressListener;
        if ((aStateFlags & wpl.STATE_IS_DOCUMENT) &&
            (aStateFlags & (wpl.STATE_START | wpl.STATE_TRANSFERRING |
                            wpl.STATE_STOP)))
          ClassicChromeTheme._scheduleApplyToWindow(this._window);
      }
    };
  },

  startupWindow: function(aWindow) {
    if (!aWindow || !aWindow.document || aWindow.__classicChromeThemeStarted)
      return;
    aWindow.__classicChromeThemeStarted = true;
    this._windows.push(aWindow);
    this.applyToWindow(aWindow);
    this._ensureObservers();
    try {
      var contentArea = aWindow.document.getElementById("appcontent");
      if (contentArea && !aWindow.__classicChromeThemeContentHooked) {
        aWindow.__classicChromeThemeContentHooked = true;
        contentArea.addEventListener("DOMContentLoaded", function(aEvent) {
          var doc = aEvent && aEvent.target;
          if (doc && doc.documentElement)
            ClassicChromeTheme._applyContentDocument(doc);
          else
            ClassicChromeTheme.applyToWindow(aWindow, false);
        }, true);
        contentArea.addEventListener("load", function() {
          ClassicChromeTheme.applyToWindow(aWindow);
        }, true);
      }
    } catch (e) {
    }
    try {
      var content = aWindow.document.getElementById("content");
      if (content && content.addProgressListener &&
          !aWindow.__classicChromeThemeProgressListener) {
        var listener = this._makeProgressListener(aWindow);
        content.addProgressListener(
          listener, Components.interfaces.nsIWebProgress.NOTIFY_ALL);
        aWindow.__classicChromeThemeProgressTarget = content;
        aWindow.__classicChromeThemeProgressListener = listener;
      }
    } catch (e) {
    }
    try {
      aWindow.addEventListener("unload", function() {
        ClassicChromeTheme.shutdownWindow(aWindow);
      }, false);
    } catch (e) {
    }
  },

  shutdownWindow: function(aWindow) {
    if (aWindow) {
      if (aWindow.__classicChromeThemeApplyTimer) {
        try {
          aWindow.clearTimeout(aWindow.__classicChromeThemeApplyTimer);
        } catch (e) {
        }
        aWindow.__classicChromeThemeApplyTimer = null;
      }
      aWindow.__classicChromeThemeApplyPending = false;
      aWindow.__classicChromeThemeApplyFrames = false;
      try {
        var target = aWindow.__classicChromeThemeProgressTarget;
        var listener = aWindow.__classicChromeThemeProgressListener;
        if (target && listener && target.removeProgressListener)
          target.removeProgressListener(listener);
      } catch (e) {
      }
      aWindow.__classicChromeThemeProgressTarget = null;
      aWindow.__classicChromeThemeProgressListener = null;
    }
    this._applyStyle(aWindow, null);
    var contentWindow = this._getContentWindow(aWindow);
    if (contentWindow)
      this._applyContentStyles(contentWindow, null);
    for (var i = this._windows.length - 1; i >= 0; --i) {
      if (this._windows[i] == aWindow)
        this._windows.splice(i, 1);
    }
    if (aWindow)
      aWindow.__classicChromeThemeStarted = false;
    if (!this._windows.length)
      this._removeObservers();
  }
};
if (window.addEventListener) {
  window.addEventListener("load", function() {
    ClassicChromeTheme.startupWindow(window);
  }, false);
}
}
