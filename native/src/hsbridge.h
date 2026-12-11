// C interface to the Belle homescreen publisher, so main.cpp never includes
// Open C++ headers (they clash with the FP2 base headers).
#ifndef HSBRIDGE_H
#define HSBRIDGE_H
extern "C" {
typedef void (*hs_event_cb)(int aEvent, void* aCtx);
int hs_init(hs_event_cb aCb, void* aCtx);       // 0 on success
int hs_publish_image(const char* aPath);        // 0 on success
void hs_close();
void hs_log(const char* aText);             // defined in main.cpp
}
#endif
