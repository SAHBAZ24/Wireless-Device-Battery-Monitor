// Production Logitech driver with a scripted HID transport; no hardware access.
#include "../src/drivers/drivers.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <map>

namespace {
std::map<std::wstring, std::vector<BYTE>> pending;
int identityQueries = 0, missedIdentityQueries = 0;
void Check(bool condition, const char* message) {
    if (!condition) { std::fprintf(stderr, "FAIL: %s\n", message); std::exit(1); }
}
HidColl Receiver(const wchar_t* endpoint) {
    HidColl c;
    c.vid=0x046D; c.pid=0xC547; c.iface=2;
    c.path=L"\\\\?\\hid#vid_046d&pid_c547&mi_02&col02#8&" + std::wstring(endpoint) + L"&0&0001#{test}";
    c.caps.UsagePage=0xFF00; c.caps.Usage=2;
    c.caps.InputReportByteLength=20; c.caps.OutputReportByteLength=20;
    return c;
}
std::vector<DeviceStatus> Poll(std::vector<HidColl> colls, int misses) {
    identityQueries=0; missedIdentityQueries=misses; pending.clear();
    PollContext ctx; ctx.colls=std::move(colls); PollLogitech(ctx); return ctx.out;
}
}
bool HidDev::Open(const HidColl& c) { c_=c; h_=reinterpret_cast<HANDLE>(1); return true; }
void HidDev::Close() { h_=INVALID_HANDLE_VALUE; }
bool HidDev::Write(const std::vector<BYTE>& request, int) {
    std::vector<BYTE> reply(20,0);
    std::copy_n(request.begin(),4,reply.begin());
    if (request[1]!=1) {
        reply[2]=0xFF; reply[3]=request[2]; reply[4]=request[3]; reply[5]=2;
    } else if (request[2]==0 && request[3]==0x1D) {
        reply[4]=4; reply[5]=2; reply[6]=0x5A;
    } else if (request[2]==0 && request[3]==0x0D) {
        unsigned feature=(request[4]<<8)|request[5];
        if (feature==0x1004) reply[4]=6;
        if (feature==0x0003) { ++identityQueries; reply[4]=identityQueries>missedIdentityQueries ? 3 : 0; }
    } else if (request[2]==6 && request[3]==0x1D) {
        reply[4]=47; reply[5]=4; reply[6]=1;
    } else if (request[2]==3 && request[3]==0x0D) {
        reply[4]=1; reply[5]=0x01; reply[6]=0x23; reply[7]=0x45; reply[8]=0x67;
    }
    pending[c_.path]=std::move(reply); return true;
}
int HidDev::Read(std::vector<BYTE>& output, int) {
    auto it=pending.find(c_.path);
    if(it==pending.end()) return -1;
    output=std::move(it->second); pending.erase(it); return static_cast<int>(output.size());
}
std::wstring HidProduct(const HidColl&) { return L"LIGHTSPEED Receiver"; }
std::wstring Hex4(USHORT value) { wchar_t text[5]; std::swprintf(text,5,L"%04X",value); return text; }
int Interpolate(int, const int*, const int*, int) { return 0; }
DeviceKind GuessKind(const std::wstring&) { return DeviceKind::Mouse; }

int main() {
    auto receiverA=Receiver(L"receiverA"), receiverB=Receiver(L"receiverB");
    auto identified=Poll({receiverA},0);
    Check(identified.size()==1 && identified[0].key==L"logi:unit:01234567", "read current hardware unit ID");
    Check(!identified[0].transportKey.empty() && identified[0].charging, "attach endpoint and preserve charging");
    auto retried=Poll({receiverA},1);
    Check(retried.size()==1 && retried[0].key==identified[0].key && identityQueries==2, "retry one missed unit-ID reply");
    auto missing=Poll({receiverA},100);
    Check(missing.size()==1 && identityQueries==2, "identity retry must be bounded");
    Check(missing[0].key==identified[0].transportKey, "derive fallback from the actual physical endpoint");
    auto two=Poll({receiverA,receiverB},100);
    Check(two.size()==2 && two[0].key!=two[1].key, "same-PID receivers must have separate fallback keys");
    auto remaining=Poll({receiverB},100);
    Check(remaining.size()==1 && remaining[0].key==two[1].key, "receiver removal must not reassign enumeration-based identities");
    std::puts("PASS: Logitech unit retry, endpoint fallback, same-model receivers and charging");
}
