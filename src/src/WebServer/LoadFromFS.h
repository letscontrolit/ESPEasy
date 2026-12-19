#ifndef WEBSERVER_WEBSERVER_LOADFROMFS_H
#define WEBSERVER_WEBSERVER_LOADFROMFS_H

#include "../WebServer/common.h"

enum loadFromFS_result_e {
    NotHandled,
    Handled,
    AccessDenied

    // TODO TD-er: Maybe add other states like "file not found"?
    // Or is this opening a security hole by adding non-relevant info?
};

loadFromFS_result_e loadFromFS(String path);

bool serve_CSS_inline();

// Send the content of a file directly to the webserver, like addHtml()
// Return is nr bytes streamed.
size_t streamFromFS(String path, bool htmlEscape = false);

#endif