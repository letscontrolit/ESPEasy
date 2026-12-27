#include "../WebServer/HTML_wrappers.h"

#include "../Static/WebStaticData.h"

#include "../WebServer/Markup.h"

#include "../Helpers/StringConverter.h"

#include "../Globals/Settings.h"

// ********************************************************************************
// HTML string re-use to keep the executable smaller
// Flash strings are not checked for duplication.
// ********************************************************************************
void wrap_html_tag(const __FlashStringHelper * tag, const String& text) {
  wrap_html_tag(String(tag), text);
}

void wrap_html_tag(const String& tag, const String& text) {
  addHtml(strformat(F("<%s>%s</%s>"),
    tag.c_str(),
    text.c_str(),
    tag.c_str()));
}

void wrap_html_tag(char tag, const String& text) {
  addHtml(strformat(
    F("<%c>%s</%c>"),
    tag,
    text.c_str(),
    tag));
}

void html_B(const __FlashStringHelper * text) {
  wrap_html_tag('b', text);
}

void html_B(const String& text) {
  wrap_html_tag('b', text);
}

void html_I(const String& text) {
  wrap_html_tag('i', text);
}

void html_U(const String& text) {
  wrap_html_tag('u', text);
}

void html_TR_TD_highlight() {
  addHtml(F("<TR class=\"highlight\"><TD>"));
}

void html_TR_TD() {
  addHtml(F("\n<TR><TD>"));
}

void html_BR() {
  addHtml(F("<BR>"));
}

void html_TR() {
  addHtml(F("\n<TR>"));
}

void html_TR_TD_height(int height) {
  html_TR();
  addHtml(strformat(
    F("<TD HEIGHT=\"%d\">"), height));
}

void html_TD() {
  addHtml(F("<TD>"));
}

void html_TD(const __FlashStringHelper * style) {
  addHtml(F("<TD style=\""));
  addHtml(style);
  addHtml(F(";\">"));
}

void html_TD(int td_cnt) {
  for (int i = 0; i < td_cnt; ++i) {
    html_TD();
  }
}
#ifdef WEBSERVER_GITHUB_COPY
int copyTextCounter = 0;

void html_reset_copyTextCounter() {
  copyTextCounter = 0;
}

void html_copyText_TD() {
  ++copyTextCounter;

  addHtml(strformat(
    F("<TD id='copyText_%d'>"), copyTextCounter));
}

// Add some recognizable token to show which parts will be copied.
void html_copyText_marker() {
  addHtml(F("&#x022C4;")); //   &diam; &diamond; &Diamond; &#x022C4; &#8900;
}
#endif

void html_add_estimate_symbol() {
  addHtml(F(" &#8793; ")); //   &#8793;  &#x2259;  &wedgeq;
}

void html_table_class_normal() {
  html_table(F("normal"));
}

void html_table_class_multirow() {
  html_table(F("multirow even"), true);
}

void html_table_class_multirow_noborder() {
  html_table(F("multirow even"), false);
}

void html_table(const __FlashStringHelper * tableclass, bool boxed) {
  html_table(String(tableclass), boxed);
}

void html_table(const String& tableclass, bool boxed) {
  addHtml(F("<table "));
  addHtmlAttribute(F("class"), tableclass);

  if (boxed) {
    addHtmlAttribute(F("border"), F("1px"));
    addHtmlAttribute(F("frame"),  F("box"));
    addHtmlAttribute(F("rules"),  F("all"));
  }
  addHtml('>');
}

void html_table_header(const __FlashStringHelper * label) {
  html_table_header(label, 0);
}

void html_table_header(const String& label) {
  html_table_header(label, 0);
}

void html_table_header(const __FlashStringHelper * label, int width) {
  html_table_header(label, F(""), F(""), width);
}

void html_table_header(const String& label, int width) {
  html_table_header(label, EMPTY_STRING, EMPTY_STRING, width);
}

void html_table_header(const __FlashStringHelper * label, const __FlashStringHelper * helpButton, int width) {
  html_table_header(label, helpButton, F(""), width);
}

void html_table_header(const String& label, const __FlashStringHelper * helpButton, int width) {
  html_table_header(label, helpButton, EMPTY_STRING, width);
}

void html_table_header(const __FlashStringHelper * label, const String& helpButton, int width) {
  html_table_header(label, helpButton, EMPTY_STRING, width);
}

void html_table_header(const String& label, const String& helpButton, int width) {
  html_table_header(label, helpButton, EMPTY_STRING, width);
}

void html_table_header(const __FlashStringHelper * label, const __FlashStringHelper * helpButton, const String& rtdHelpButton, int width) {
  html_table_header(String(label), String(helpButton), rtdHelpButton, width);
}

void html_table_header(const String& label, const __FlashStringHelper * helpButton, const String& rtdHelpButton, int width) {
  html_table_header(label, String(helpButton), rtdHelpButton, width);
}

void html_table_header(const __FlashStringHelper * label, const String& helpButton, const String& rtdHelpButton, int width) {
  html_table_header(String(label), helpButton, rtdHelpButton, width);
}

void html_table_header(const __FlashStringHelper * label, const __FlashStringHelper * helpButton, const __FlashStringHelper * rtdHelpButton, int width) {
  html_table_header(String(label), String(helpButton), String(rtdHelpButton), width);
}

void html_table_header(const String& label, const __FlashStringHelper * helpButton, const __FlashStringHelper * rtdHelpButton, int width) {
  html_table_header(label, String(helpButton), String(rtdHelpButton), width);
}

void html_table_header(const __FlashStringHelper * label, const String& helpButton, const __FlashStringHelper * rtdHelpButton, int width) {
  html_table_header(String(label), helpButton, String(rtdHelpButton), width);
}

void html_table_header(const String& label, const String& helpButton, const String& rtdHelpButton, int width) {
  addHtml(F("<TH"));

  if (width > 0) {
    addHtml(strformat(
      F(" style='width:%dpx;'"), width));
  }
  addHtml('>');
  addHtml(label);

  if (helpButton.length() > 0) {
    addHelpButton(helpButton);
  }

  if (rtdHelpButton.length() > 0) {
    addRTDHelpButton(rtdHelpButton);
  }
  addHtml(F("</TH>"));
}

void html_end_table() {
  addHtml(F("</table>"));
}

void html_end_form() {
  addHtml(F("</form>"));
}

void html_add_button_prefix() {
  html_add_button_prefix(EMPTY_STRING, true);
}

void html_add_button_prefix(const __FlashStringHelper * classes, bool enabled) {
  html_add_button_prefix(String(classes), enabled);
}

void html_add_button_prefix(const String& classes, bool enabled) {
  addHtml(F(" <a class='button link"));

  if (classes.length() > 0) {
    addHtml(' ');
    addHtml(classes);
  }

  if (!enabled) {
    addDisabled();
  }
  addHtml('\'');

  if (!enabled) {
    addDisabled();
  }
  addHtml(F(" href='"));
}

void html_add_wide_button_prefix() {
  html_add_wide_button_prefix(EMPTY_STRING, true);
}

void html_add_wide_button_prefix(const String& classes, bool enabled) {
  html_add_button_prefix(concat(F("wide "), classes), enabled);
}

void html_add_form() {
  addHtml(F("<form name='frmselect' method='post'>"));
}

void html_add_JQuery_script(const __FlashStringHelper * url)
{
  addHtml(F("<script src=\""));
  addHtml(url);
  addHtml(F("\"></script>"));
}

void html_add_JQuery_script() {
  #ifndef CDN_URL_JQUERY
    #define CDN_URL_JQUERY "https://code.jquery.com/jquery-3.6.4.min.js"
  #endif // ifndef CDN_URL_JQUERY
  html_add_JQuery_script(F(CDN_URL_JQUERY));
}

#if FEATURE_CHART_JS
void html_add_ChartJS_script() {
  // To update the CDN link go to: https://www.chartjs.org/docs/latest/getting-started/installation.html
  // - Select a CDN (jsdelivr is fine)
  // - Select the chart.js file (may be called chart.umd.min.js) and copy the url
  // - Replace the url in below script src element, keeping the quotes
  #ifndef CDN_URL_CHART_JS
    #define CDN_URL_CHART_JS "https://cdn.jsdelivr.net/npm/chart.js@4.5.1/dist/chart.umd.min.js"
  #endif // ifndef CDN_URL_CHART_JS

  #ifndef CDN_URL_CHART_JS_ADAPTER_DATE
    #define CDN_URL_CHART_JS_ADAPTER_DATE "https://cdn.jsdelivr.net/npm/chartjs-adapter-date-fns/dist/chartjs-adapter-date-fns.bundle.min.js"
  #endif

  #ifndef CDN_URL_CHART_JS_HAMMERJS
    #define CDN_URL_CHART_JS_HAMMERJS "https://cdn.jsdelivr.net/npm/hammerjs@2.0.8"
  #endif

  #ifndef CDN_URL_CHART_JS_PLUGIN_ZOOM
    #define CDN_URL_CHART_JS_PLUGIN_ZOOM "https://cdn.jsdelivr.net/npm/chartjs-plugin-zoom@2.0.1/dist/chartjs-plugin-zoom.min.js"
  #endif

  #ifndef CDN_URL_CHART_JS_LUXON
    // Timestack internally uses Luxon for locale-aware time formatting.
    #define CDN_URL_CHART_JS_LUXON "https://cdn.jsdelivr.net/npm/luxon@3.4.4/build/global/luxon.min.js"
  #endif

  #ifndef CDN_URL_CHART_JS_PLUGIN_SCALE_TIMESTACK
    // Timestack tries hard to choose the ticks looking nice for humans, i.e. 14:00, 14:30, 15:00, 15:30 in hourly view and 1, 5, 10, 15, 25 days of the month in daily view.
    // See: https://github.com/jkmnt/chartjs-scale-timestack
    #define CDN_URL_CHART_JS_PLUGIN_SCALE_TIMESTACK "https://cdn.jsdelivr.net/npm/chartjs-scale-timestack/dist/chartjs-scale-timestack.min.js"
  #endif

  html_add_JQuery_script(F(CDN_URL_CHART_JS));
  html_add_JQuery_script(F(CDN_URL_CHART_JS_ADAPTER_DATE));
  html_add_JQuery_script(F(CDN_URL_CHART_JS_HAMMERJS));
  html_add_JQuery_script(F(CDN_URL_CHART_JS_PLUGIN_ZOOM));
  html_add_JQuery_script(F(CDN_URL_CHART_JS_LUXON));
  html_add_JQuery_script(F(CDN_URL_CHART_JS_PLUGIN_SCALE_TIMESTACK));
}
#endif // if FEATURE_CHART_JS

#if FEATURE_RULES_EASY_COLOR_CODE
void html_add_Easy_color_code_script() {
  serve_JS(JSfiles_e::EasyColorCode_codemirror);
  serve_JS(JSfiles_e::EasyColorCode_espeasy);
  serve_JS(JSfiles_e::EasyColorCode_cm_plugins);
}
#endif

void html_add_autosubmit_form() {
  html_add_script(F("<!--\n"
            // "function dept_onchange(frmselect) {frmselect.submit();}"
            "function dept_onchange(e){e.submit()}"
            // "function task_select_onchange(frmselect) {var element = document.getElementById('nosave'); if (typeof(element) != 'undefined' && element != null) {element.disabled = false; element.checked = true;} frmselect.submit();}"
            "function task_select_onchange(e){var n=document.getElementById('nosave');void 0!==n&&null!=n&&(n.disabled=!1,n.checked=!0),e.submit()}"
            // "function rules_set_onchange(rulesselect) {document.getElementById('rules').disabled = true; rulesselect.submit();}"
            "function rules_set_onchange(e){document.getElementById('rules').disabled=!0,e.submit()}"
            "\n//-->"), false);
}

void html_add_script(const __FlashStringHelper * script, bool defer) {
  html_add_script(defer);
  addHtml(script);
  html_add_script_end();
}

void html_add_script(const String& script, bool defer) {
  html_add_script(defer);
  addHtml(script);
  html_add_script_end();
}

void html_add_script(bool defer) {
  html_add_script_arg(F(""), defer);
}

void html_add_script_arg(const __FlashStringHelper * script_arg, bool defer) {
  addHtml(F("<script"));

  addHtml(' ');
  addHtml(script_arg);

  if (defer) {
    addHtml(F(" defer"));
  }
  addHtml('>');
}

void html_add_script_end() {
  addHtml(F("</script>"));
}

// if there is an error-string, add it to the html code with correct formatting
void addHtmlError(const __FlashStringHelper * error) {
  addHtmlError(String(error));
}

void addHtmlError(const String& error) {
  if (error.length() > 0)
  {
    addLog(LOG_LEVEL_ERROR, error);
    addHtml(F("<div class=\""));

    if (error.startsWith(F("Warn"))) {
      addHtml(F("warning"));
    } else {
      addHtml(F("alert"));
    }
    addHtml(F("\"><span class=\"closebtn\" onclick=\"this.parentElement.style.display='none';\">&times;</span>"));
    addHtml(error);
    addHtml(F("</div>"));
  }
}

void addHtml(const char& char1) {
  TXBuffer += char1;
}

void addHtml(const char& char1, const char& char2) {
  TXBuffer += char1;
  TXBuffer += char2;
}

void addHtml(const __FlashStringHelper * html) {
  TXBuffer.addFlashString((PGM_P)html);
}

void addHtml(const String& html) {
  TXBuffer += html;
}

void addHtml(String&& html) {
  TXBuffer += html;
}

void addHtml_pre(const String& html) {
  addHtml(F("<pre>"));
  addHtml(html);
  addHtml(F("</pre>"));
}

void addHtmlInt(int8_t int_val) {
  addHtml(String(int_val));
}

void addHtmlInt(uint8_t int_val) {
  addHtml(String(int_val));
}

void addHtmlInt(int16_t int_val) {
  addHtml(String(int_val));
}

#if ESP_IDF_VERSION_MAJOR >= 5
#ifndef __riscv
void addHtmlInt(int int_val) {
  addHtml(String(int_val));
}

void addHtmlInt(unsigned int int_val) {
  addHtml(String(int_val));
}
#endif
#endif

void addHtmlInt(int32_t int_val) {
  addHtml(String(int_val));
}

void addHtmlInt(uint32_t int_val) {
  addHtml(String(int_val));
}

void addHtmlInt(int64_t int_val) {
  addHtml(ll2String(int_val));
}

void addHtmlInt(uint64_t int_val) {
  addHtml(ull2String(int_val));
}

void addHtmlFloat(const float& value, uint8_t nrDecimals) {
  addHtml(toString(value, nrDecimals));
}

/*
void addHtmlFloat_NaN_toNull(const float& value, uint8_t nrDecimals) {
  String res;
  if (toValidString(res, value, nrDecimals)) {
    addHtml(res);
  } else {
    addHtml(F("null"));
  }
}
*/

#if FEATURE_USE_DOUBLE_AS_ESPEASY_RULES_FLOAT_TYPE
void addHtmlFloat(const double& value, uint8_t nrDecimals) {
  addHtml(doubleToString(value, nrDecimals));
}

/*
void addHtmlFloat_NaN_toNull(const double& value, uint8_t nrDecimals) {
  String res;
  if (doubleToValidString(res, value, nrDecimals)) {
    addHtml(res);
  } else {
    addHtml(F("null"));
  }
}
*/

#endif


void addEncodedHtml(const __FlashStringHelper * html) {
  // FIXME TD-er: What about the function htmlStrongEscape ??
  addEncodedHtml(String(html));
}

void addEncodedHtml(const String& html) {
  // FIXME TD-er: What about the function htmlStrongEscape ??
  String copy(html);

  htmlEscape(copy);
  addHtml(copy);
}

void addHtmlAttribute(char label, int value) {
  addHtmlAttribute(String(label), value);
}

void addHtmlAttribute(char label, float value) {
  addHtmlAttribute(String(label), toString(value, 2));
}

void addHtmlAttribute(const __FlashStringHelper * label, int value) {
  addHtml(' ');
  addHtml(label);
  addHtml('=');
  addHtmlInt(value);
  addHtml(' ');
}

void addHtmlAttribute(const __FlashStringHelper * label, float value) {
  addHtmlAttribute(label, toString(value, 2));
}

void addHtmlAttribute(const String& label, int value) {
  addHtml(strformat(F(" %s=%d "), label.c_str(), value));
}

void addHtmlAttribute(const __FlashStringHelper * label, const __FlashStringHelper * value) {
  addHtmlAttribute(label, String(value));
}

void addHtmlAttribute(const __FlashStringHelper * label, const String& value) {
  addHtmlAttribute(String(label), value);
}

void addHtmlAttribute(const String& label, const String& value) {
  // Value must be encoded, or else any quote in the value will end the attribute
  String encoded(value);

  htmlEscape(encoded);
  addHtml(strformat(F(" %s=\'%s\' "), label.c_str(), encoded.c_str()));
}

void addDisabled() {
  addHtml(F(" disabled"));
}

void addHtmlLink(const String& htmlclass, const String& url, const String& label) {
  addHtml(F(" <a "));
  addHtmlAttribute(F("class"),  htmlclass);
  addHtmlAttribute(F("href"),   url);
  addHtmlAttribute(F("target"), F("_blank"));
  addHtml('>');
  addHtml(label);
  addHtml(F("</a>"));
}

void addHtmlDiv(const __FlashStringHelper * htmlclass, const String& content, const String& id, const String& attribute)
{
  addHtmlDiv(String(htmlclass), content, id, attribute);
}


void addHtmlDiv(const String& htmlclass) {
  addHtmlDiv(htmlclass, EMPTY_STRING);
}

void addHtmlDiv(const String& htmlclass, const String& content) {
  addHtmlDiv(htmlclass, content, EMPTY_STRING);
}

void addHtmlDiv(const String& htmlclass, const String& content, const String& id, const String& attribute) {
  addHtml(F(" <div "));
  addHtmlAttribute(F("class"), htmlclass);
  if (id.length() > 0) {
    addHtmlAttribute(F("id"), id);
  }
  if (attribute.length() > 0) {
    addHtml(' ');
    addHtml(attribute);
  }
  addHtml('>');
  addHtml(content);
  addHtml(F("</div>"));
}

void addEnabled(boolean enabled)
{
  addHtml(F("<span class='enabled "));

  if (enabled) {
    addHtml(F("on'>&#10004;"));
  }
  else {
    addHtml(F("off'>&#10060;"));
  }
  addHtml(F("</span>"));
}

void addGpioHtml(int8_t pin) {
  if (pin == -1) { return; }
  addHtml(formatGpioLabel(pin, false));

  if (
#if FEATURE_SPI
    Settings.isSPI_pin(pin) ||
#endif
#if FEATURE_I2C
      Settings.isI2C_pin(pin) ||
#endif
#if FEATURE_ETHERNET
      Settings.isEthernetPin(pin) ||
      Settings.isEthernetPinOptional(pin)||
#endif
    false) {
    addHtml(' ');
    addHtml(F(HTML_SYMBOL_WARNING));
  }
}

void Label_Gpio_toHtml(const __FlashStringHelper *label, const String& gpio_pin_descr) {
  addHtml(label);
  addHtml(':');
  addHtml(F("&nbsp;"));
  addHtml(gpio_pin_descr);
}
