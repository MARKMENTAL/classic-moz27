/* -*- Mode: Java; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * Version: MPL 1.1/GPL 2.0/LGPL 2.1
 *
 * The contents of this file are subject to the Mozilla Public License Version
 * 1.1 (the "License"); you may not use this file except in compliance with
 * the License. You may obtain a copy of the License at
 * http://www.mozilla.org/MPL/
 *
 * Software distributed under the License is distributed on an "AS IS" basis,
 * WITHOUT WARRANTY OF ANY KIND, either express or implied. See the License
 * for the specific language governing rights and limitations under the
 * License.
 *
 * The Original Code is Mozilla.org Code.
 *
 * The Initial Developer of the Original Code is
 * Doron Rosenberg.
 * Portions created by the Initial Developer are Copyright (C) 2001
 * the Initial Developer. All Rights Reserved.
 *
 * Contributor(s):
 *   Jonas Jørgensen <jonasj@jonasj.dk>
 *
 * Alternatively, the contents of this file may be used under the terms of
 * either the GNU General Public License Version 2 or later (the "GPL"), or
 * the GNU Lesser General Public License Version 2.1 or later (the "LGPL"),
 * in which case the provisions of the GPL or the LGPL are applicable instead
 * of those above. If you wish to allow use of your version of this file only
 * under the terms of either the GPL or the LGPL, and not to allow others to
 * use your version of this file under the terms of the MPL, indicate your
 * decision by deleting the provisions above and replace them with the notice
 * and other provisions required by the GPL or the LGPL. If you do not delete
 * the provisions above, a recipient may use your version of this file under
 * the terms of any one of the MPL, the GPL or the LGPL.
 *
 * ***** END LICENSE BLOCK ***** */

const pref = Components.classes["@mozilla.org/preferences;1"].getService(Components.interfaces.nsIPref);

// need it globally, but can only set it in startup()
var data;

const POLICY_CONTRACTID = "@mozilla.org/javascript/site-policy;1";

function GetPolicyService() {
  return Components.classes[POLICY_CONTRACTID]
    .getService(Components.interfaces.nsIJavascriptSitePolicy);
}

function UpdateSiteButtons() {
  var input = document.getElementById("siteInput");
  var allowButton = document.getElementById("allowSiteButton");
  if (input && allowButton)
    allowButton.disabled = !input.value.replace(/^\s+|\s+$/g, "");

  var list = document.getElementById("siteList");
  var hasSelection = list && list.selectedItem;
  var reapprove = document.getElementById("reapproveSiteButton");
  var remove = document.getElementById("removeSiteButton");
  if (reapprove)
    reapprove.disabled = !hasSelection;
  if (remove)
    remove.disabled = !hasSelection;
}

function SiteErrorMessage(code) {
  switch (code) {
    case "scheme":
      return "Only http:// sites can be allowlisted for public web pages.";
    case "literal":
      return "IP address literals cannot be allowlisted here. Use the LAN or localhost toggle for local addresses.";
    case "local":
      return "Local hostnames are controlled by the LAN, localhost, or file:// toggles below.";
    case "invalid":
      return "Enter a valid HTTP URL or hostname.";
    case "dns-mismatch":
      return "The system resolver, 1.1.1.1, and 8.8.8.8 did not agree on the site's IP addresses. The site was not allowed.";
    case "dns-private":
      return "The resolved address is not a public internet address. Use the LAN or localhost toggle instead.";
    case "dns-empty":
      return "No IP addresses were returned for this site.";
    case "dns-nxdomain":
      return "The domain name was not found.";
    case "dns-truncated":
      return "The DNS response was truncated and could not be verified; the site was not allowed.";
    case "dns-timeout":
    case "dns-send":
    case "dns-recv":
    case "dns-socket":
    case "dns-server":
    case "dns-system":
    case "dns-servfail":
    case "dns-rcode":
    case "dns-malformed":
      return "DNS verification failed (" + code + "). The site was not allowed.";
    case "missing":
      return "The selected site is no longer in the allowlist.";
    default:
      return "Could not complete the request: " + code;
  }
}

function SiteStateReason(code, observed) {
  if (code == "ip-mismatch")
    return "The resolved IP addresses changed since this site was approved.";
  if (code == "reapproval-required")
    return "The previous DNS address change requires explicit re-approval.";
  if (code == "dns-timeout" || code == "dns-system" ||
      code == "dns-servfail" || code == "dns-empty" || code == "dns-rcode" ||
      code == "dns-malformed" || code == "dns-truncated")
    return "The site could not be verified with DNS (" + code + ").";
  return code || "The site must be reviewed before JavaScript is enabled.";
}

function RenderPolicySites() {
  var svc = GetPolicyService();
  var list = document.getElementById("siteList");
  while (list.firstChild)
    list.removeChild(list.firstChild);

  var warnings = [];
  var count = svc.siteCount;
  for (var i = 0; i < count; i++) {
    var host = svc.getSiteHost(i);
    var port = svc.getSitePort(i);
    var approved = svc.getSiteApprovedIPs(i);
    var observed = svc.getSiteObservedIPs(i);
    var state = svc.getSiteState(i);
    var error = svc.getSiteError(i);
    var label = host + (port == 80 ? "" : ":" + port) +
      "  [" + (state == 0 ? "Enabled" : "Needs review") + "]  " + approved;

    var item = document.createElement("listitem");
    item.setAttribute("label", label);
    item.setAttribute("siteHost", host);
    item.setAttribute("sitePort", port);
    item.setAttribute("siteState", state);
    var detail = "Previously trusted IPs: " + approved.replace(/,/g, ", ") +
      "\nCurrent resolved IPs: " +
      (observed ? observed.replace(/,/g, ", ") : "DNS lookup failed");
    item.setAttribute("tooltiptext", detail);
    list.appendChild(item);

    if (state != 0) {
      var changed = (error == "ip-mismatch" || error == "reapproval-required");
      warnings.push(host + (port == 80 ? "" : ":" + port) + ": " +
        (changed ? "resolved IP address changed"
                 : SiteStateReason(error, observed)) +
        "; JavaScript disabled.");
    }
  }

  var warnBox = document.getElementById("javascriptWarningBox");
  var warnText = document.getElementById("javascriptWarningText");
  while (warnText.firstChild)
    warnText.removeChild(warnText.firstChild);
  if (warnings.length > 0) {
    for (var w = 0; w < warnings.length; w++) {
      var desc = document.createElement("description");
      desc.appendChild(document.createTextNode(warnings[w]));
      warnText.appendChild(desc);
    }
    var advice = document.createElement("description");
    advice.appendChild(document.createTextNode(
      "Review from a more secure browser before re-approving. Select the " +
      "site and click Re-approve only if you trust it after the IP change."));
    warnText.appendChild(advice);
    warnBox.hidden = false;
  } else {
    warnBox.hidden = true;
  }
  UpdateSiteButtons();
}

function RenderLocalToggles() {
  var svc = GetPolicyService();
  document.getElementById("allowLAN").checked = svc.allowLAN;
  document.getElementById("allowLocalhost").checked = svc.allowLocalhost;
  document.getElementById("allowFile").checked = svc.allowFile;
}

function RefreshPolicySites() {
  try {
    GetPolicyService().refreshSites();
  } catch (e) {
  }
  document.getElementById("siteChecking").hidden = true;
  RenderPolicySites();
}

function InitPolicyUI() {
  RenderLocalToggles();
  RenderPolicySites();
  document.getElementById("siteMessage").value = "";
  document.getElementById("siteMessage").hidden = true;
  document.getElementById("siteChecking").hidden = false;
  document.getElementById("allowSiteButton").disabled = true;
  document.getElementById("reapproveSiteButton").disabled = true;
  document.getElementById("removeSiteButton").disabled = true;
  setTimeout("RefreshPolicySites()", 0);
}

function SetLocalToggle(which, enabled) {
  var svc = GetPolicyService();
  if (which == "lan")
    svc.setAllowLAN(enabled);
  else if (which == "localhost")
    svc.setAllowLocalhost(enabled);
  else if (which == "file")
    svc.setAllowFile(enabled);
}

function AddSite() {
  var input = document.getElementById("siteInput");
  var msg = document.getElementById("siteMessage");
  var err = GetPolicyService().addSite(input.value);
  if (err) {
    msg.value = SiteErrorMessage(err);
    msg.hidden = false;
    return;
  }
  input.value = "";
  msg.value = "";
  msg.hidden = true;
  RenderPolicySites();
}

function GetSelectedSite() {
  var list = document.getElementById("siteList");
  var item = list.selectedItem;
  if (!item)
    return null;
  return { host: item.getAttribute("siteHost"),
           port: parseInt(item.getAttribute("sitePort"), 10) };
}

function ReapproveSite() {
  var site = GetSelectedSite();
  if (!site)
    return;
  var err = GetPolicyService().reapproveSite(site.host, site.port);
  var msg = document.getElementById("siteMessage");
  if (err) {
    msg.value = SiteErrorMessage(err);
    msg.hidden = false;
  } else {
    msg.value = "";
    msg.hidden = true;
  }
  RenderPolicySites();
}

function RemoveSite() {
  var site = GetSelectedSite();
  if (!site)
    return;
  GetPolicyService().removeSite(site.host, site.port);
  document.getElementById("siteMessage").value = "";
  document.getElementById("siteMessage").hidden = true;
  RenderPolicySites();
}

function getPrefValueForCheckbox(prefName){
  var prefValue = false;

  try {
    prefValue = pref.GetBoolPref(prefName);
  }
  catch(e) {}

  return !prefValue;
}

function Startup(){
  data = parent.hPrefWindow.wsm.dataManager.pageData["chrome://communicator/content/pref/pref-scripts.xul"];

  if (!("scriptData" in data)){
    var changedList = ["allowWindowOpenChanged", "allowTargetNewChanged",
                       "allowWindowMoveResizeChanged", "allowWindowStatusChangeChanged",
                       "allowWindowFlipChanged", "allowImageSrcChangeChanged",
                       "allowDocumentCookieSetChanged", "allowDocumentCookieGetChanged"];
    data.scriptData = [];
    for (var run = 0; run < changedList.length; run++ ){
      data.scriptData[changedList[run]] = [];
      data.scriptData[changedList[run]].value = false;
    }

    document.getElementById("allowWindowOpen").checked = getPrefValueForCheckbox("dom.disable_open_during_load");
    document.getElementById("allowTargetNew").checked = getPrefValueForCheckbox("browser.block.target_new_window");
    document.getElementById("allowWindowMoveResize").checked = getPrefValueForCheckbox("dom.disable_window_move_resize");
    document.getElementById("allowWindowFlip").checked = getPrefValueForCheckbox("dom.disable_window_flip");
    document.getElementById("allowWindowStatusChange").checked = getPrefValueForCheckbox("dom.disable_window_status_change");
    document.getElementById("allowImageSrcChange").checked = getPrefValueForCheckbox("dom.disable_image_src_set");
    document.getElementById("allowDocumentCookieGet").checked = getPrefValueForCheckbox("dom.disable_cookie_get");
    document.getElementById("allowDocumentCookieSet").checked = getPrefValueForCheckbox("dom.disable_cookie_set");
  } else {
    document.getElementById("allowWindowOpen").checked = data["allowWindowOpen"].checked;
    document.getElementById("allowTargetNew").checked = data["allowTargetNew"].checked;
    document.getElementById("allowWindowMoveResize").checked = data["allowWindowMoveResize"].checked;
    document.getElementById("allowWindowFlip").checked = data["allowWindowFlip"].checked;
    document.getElementById("allowWindowStatusChange").checked = data["allowWindowStatusChange"].checked;
    document.getElementById("allowImageSrcChange").checked = data["allowImageSrcChange"].checked;
    document.getElementById("allowDocumentCookieSet").checked = data["allowDocumentCookieSet"].checked;
    document.getElementById("allowDocumentCookieGet").checked = data["allowDocumentCookieGet"].checked;
  }

  document.getElementById("AllowList").addEventListener("CheckboxStateChange", onCheckboxCheck, false);
  parent.hPrefWindow.registerOKCallbackFunc(doOnOk);
  InitPolicyUI();
}

function doOnOk(){
  function getCheckboxValue(name){
    if ("onCheckboxCheck" in window)
      return document.getElementById(name).checked;

    return data[name].checked;
  }

  var data = parent.hPrefWindow.wsm.dataManager.pageData["chrome://communicator/content/pref/pref-scripts.xul"];

  if (data.scriptData["allowWindowOpenChanged"].value){
    parent.hPrefWindow.setPref("bool", "dom.disable_open_during_load",
      !getCheckboxValue('allowWindowOpen'));
  }
  if (data.scriptData["allowTargetNewChanged"].value){
    parent.hPrefWindow.setPref("bool", "browser.block.target_new_window",
      !getCheckboxValue('allowTargetNew'));
  }
  if (data.scriptData["allowWindowMoveResizeChanged"].value){
    parent.hPrefWindow.setPref("bool", "dom.disable_window_move_resize",
      !getCheckboxValue('allowWindowMoveResize'));
  }
  if (data.scriptData["allowWindowStatusChangeChanged"].value){
    parent.hPrefWindow.setPref("bool", "dom.disable_window_status_change",
      !getCheckboxValue("allowWindowStatusChange"));
  }
  if (data.scriptData["allowWindowFlipChanged"].value){
    parent.hPrefWindow.setPref("bool", "dom.disable_window_flip",
      !getCheckboxValue("allowWindowFlip"));
  }
  if (data.scriptData["allowDocumentCookieSetChanged"].value){
    parent.hPrefWindow.setPref("bool", "dom.disable_cookie_set",
      !getCheckboxValue("allowDocumentCookieSet"));
  }
  if (data.scriptData["allowDocumentCookieGetChanged"].value){
    parent.hPrefWindow.setPref("bool", "dom.disable_cookie_get",
      !getCheckboxValue("allowDocumentCookieGet"));
  }
  if (data.scriptData["allowImageSrcChangeChanged"].value){
    parent.hPrefWindow.setPref("bool", "dom.disable_image_src_set",
      !getCheckboxValue("allowImageSrcChange"));
  }
}

function onCheckboxCheck(event)
{
  data.scriptData[event.target.id+"Changed"].value = !data.scriptData[event.target.id+"Changed"].value;
}
