#ifndef WEBSERVER_WEBSERVER_ACCESSCONTROL_H
#define WEBSERVER_WEBSERVER_ACCESSCONTROL_H

#include "../WebServer/common.h"

#include <IPAddress.h>

// ********************************************************************************
// Allowed IP range check
// ********************************************************************************
bool clientIPinSubnetDefaultNetwork();

bool clientIPallowed();


void clearAccessBlock();

// ********************************************************************************
// Add a IP Access Control select dropdown list
// ********************************************************************************
void addIPaccessControlSelect(const String& name, int choice);

// ********************************************************************************
// Login state check
// ********************************************************************************
bool isLoggedIn(bool mustProvideLogin = true);

// ********************************************************************************
// Logout page, makes the browser forget the login credentials
// ********************************************************************************
void handle_logout();


#endif