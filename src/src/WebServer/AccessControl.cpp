#include "../WebServer/AccessControl.h"

#include "../DataTypes/FormSelectorOptions.h"

#include "../ESPEasyCore/ESPEasy_Log.h"
#include "../ESPEasyCore/ESPEasyRules.h"

#include "../../ESPEasy/net/ESPEasyNetwork.h"
#include "../../ESPEasy/net/wifi/ESPEasyWifi.h"

#include "../Globals/SecuritySettings.h"
#include "../Globals/Settings.h"
#include "../Globals/Services.h"

#include "../Helpers/Networking.h"
#include "../Helpers/StringConverter.h"

#include "../WebServer/Markup.h"

#include "../../ESPEasy/net/Helpers/NWAccessControl.h"



bool clientIPinSubnetDefaultNetwork() {
  return NWPlugin::ipInRange(
    web_server.client().remoteIP(), 
    ESPEasy::net::NetworkID(), 
    ESPEasy::net::NetworkBroadcast());
}

bool clientIPallowed(bool sendResponse)
{
  #if ESP_IDF_VERSION_MAJOR>=5
  // FIXME TD-er: remoteIP() is reporting incorrect value
//  return true;
  #endif
  const IPAddress remoteIP = web_server.client().remoteIP();
  if (!IPAddressSet(remoteIP))
  {
    // FIXME TD-er: Must see what's going on here, why the client doesn't send remote IP for some reason
    return true;
  }
  const bool blockedByInterface = ESPEasy::net::ipBlockedByNetworkInterface(remoteIP, web_server.client().localIP());

  if (!blockedByInterface && ESPEasy::net::ipInAllowedSubnet(remoteIP)) {
    return true;
  }

  if (!sendResponse) { return false; }

  String response = concat(F("IP blocked: "), formatIP(remoteIP));
  web_server.send(403, F("text/html"), response);

  if (loglevelActiveFor(LOG_LEVEL_ERROR)) {
    if (blockedByInterface) {
      response += F(" Web access blocked on network interface");
    } else {
      response += F(" Allowed: ");
      response += ESPEasy::net::describeAllowedIPrange(remoteIP);
    }
    addLogMove(LOG_LEVEL_ERROR, response);
  }
  return false;
}

void clearAccessBlock()
{
  SecuritySettings.IPblockLevel = ALL_ALLOWED;
}

// ********************************************************************************
// Add a IP Access Control select dropdown list
// ********************************************************************************
void addIPaccessControlSelect(const String& name, int choice)
{
  const __FlashStringHelper *  options[] = { F("Allow All"), F("Allow Local Subnet"), F("Allow IP range") };

  const FormSelectorOptions selector(NR_ELEMENTS(options), options);
  selector.addSelector(name, choice);
}



// Client that was just logged out, cleared after the next successful login from this IP
static bool      loggedOut = false;
static IPAddress loggedOutClientIP;

static bool validCredentials()
{
  const String www_username = F(DEFAULT_ADMIN_USERNAME);

  return web_server.authenticate(www_username.c_str(), SecuritySettings.Password);
}

static void requestLogin(const String& authFailMsg)
{
#ifdef CORE_PRE_2_5_0

  // See https://github.com/esp8266/Arduino/issues/4717
  HTTPAuthMethod mode = BASIC_AUTH;
#else // ifdef CORE_PRE_2_5_0
  HTTPAuthMethod mode = DIGEST_AUTH;
#endif // ifdef CORE_PRE_2_5_0
  const String message = F("Login Required (default user: " DEFAULT_ADMIN_USERNAME ")");
  web_server.requestAuthentication(mode, message.c_str(), authFailMsg);
}

// ********************************************************************************
// Login state check
// ********************************************************************************
bool isLoggedIn(bool mustProvideLogin)
{
  if (!clientIPallowed()) { return false; }

  if (!SecuritySettings.hasAdminPassword()) { return true; }

  if (validCredentials()) {
    if (loggedOut && (web_server.client().remoteIP() == loggedOutClientIP)) {
      loggedOut = false;
    }
    return true;
  }

  if (!mustProvideLogin) {
    return false;
  }

  // Basic Auth Method with Custom realm and Failure Response
  // return server.requestAuthentication(BASIC_AUTH, www_realm, authFailResponse);
  // Digest Auth Method with realm="Login Required" and empty Failure Response
  // return server.requestAuthentication(DIGEST_AUTH);
  // Digest Auth Method with Custom realm and empty Failure Response
  // return server.requestAuthentication(DIGEST_AUTH, www_realm);
  // Digest Auth Method with Custom realm and Failure Response
  requestLogin(EMPTY_STRING);

  if (Settings.UseRules)
  {
    String event = F("Login#Failed");

    // TD-er: Do not add to the eventQueue, but execute right now.
    rulesProcessing(event);
  }

  return false;
}

// ********************************************************************************
// Logout page
// The browser keeps sending the credentials until these are rejected.
// So reject valid credentials once, using the same realm as used for the login.
// ********************************************************************************
void handle_logout()
{
  if (!clientIPallowed()) { return; }

  const bool hasPassword = SecuritySettings.hasAdminPassword();

  if (hasPassword) {
    const IPAddress remoteIP = web_server.client().remoteIP();
    const bool loginAgain    = loggedOut && (remoteIP == loggedOutClientIP);
    const bool valid         = validCredentials();

    if (!valid || !loginAgain) {
      if (valid) {
        loggedOut         = true;
        loggedOutClientIP = remoteIP;
      }

      // Don't use isLoggedIn() here, as that will also generate the event Login#Failed
      // The message is shown when the user cancels the login dialog of the browser.
      requestLogin(F("<html><body><h1>Logged out</h1><a href='/'>Login</a></body></html>"));
      return;
    }

    // Logged in again, using the login dialog shown by the logout
    loggedOut = false;
  }

  web_server.sendHeader(F("Location"), F("/"), true);
  web_server.send(302, F("text/plain"), EMPTY_STRING);
}
