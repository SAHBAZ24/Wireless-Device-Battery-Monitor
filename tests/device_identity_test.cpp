#include "../src/device_identity.h"
#include <cstdio>
#include <cstdlib>

void Check(bool value, const char* message) {
    if (!value) { std::fprintf(stderr, "FAIL: %s\n", message); std::exit(1); }
}
DeviceStatus Device(const wchar_t* key, const wchar_t* link, const wchar_t* name = L"Logitech mouse") {
    DeviceStatus s;
    s.key = key; s.transportKey = link; s.name = name;
    s.kind = DeviceKind::Mouse; s.percent = 47; s.via = L"Logitech receiver";
    return s;
}
int main() {
    identity::Resolver resolver;
    auto fallback = Device(L"logi:C547:1", L"receiver-A:1");
    auto identified = Device(L"logi:unit:AAAA", L"receiver-A:1");
    auto oldFallback = resolver.Normalize({fallback})[0];
    Check(oldFallback.key == fallback.transportKey, "fallback identity must use the physical endpoint");
    auto current = resolver.Normalize({identified});
    Check(current.size() == 1 && resolver.Replaced(oldFallback, current),
          "a new unit ID must evict the endpoint fallback from the grace cache");
    current = resolver.Normalize({fallback});
    Check(current.size() == 1 && resolver.Replaced(identified, current),
          "a missed unit-ID reply must replace the old display entry instead of adding a dim duplicate");
    Check(current[0].key == fallback.transportKey, "a missing reply must not invent a physical unit ID");

    auto cable = Device(L"logi:unit:AAAA", L"cable-A:255");
    cable.via = L"USB / Bluetooth"; cable.charging = true; cable.percent = 48;
    auto merged = resolver.Normalize({identified, cable});
    Check(merged.size() == 1 && merged[0].charging && merged[0].percent == 48,
          "receiver and cable with one physical unit ID must produce one fresh charging entry");
    Check(resolver.Replaced(oldFallback, merged), "receiver evidence must survive selection of the cable reading");
    merged = resolver.Normalize({cable, identified});
    Check(merged.size() == 1 && merged[0].charging, "deduplication must not depend on enumeration order");

    auto second = Device(L"logi:unit:BBBB", L"receiver-B:1");
    current = resolver.Normalize({identified, second});
    Check(current.size() == 2, "two real same-model mice must remain separate");
    resolver.Normalize({second});
    Check(!resolver.Replaced(identified, {second}), "another same-model mouse must not evict a sleeping device");
    auto unknownSecond = Device(L"logi:C547#2:1", L"receiver-C:1");
    current = resolver.Normalize({identified, unknownSecond});
    Check(current.size() == 2 && current[1].key == unknownSecond.transportKey,
          "unrelated links must not be joined by name or battery percentage");

    auto replacement = Device(L"logi:unit:CCCC", L"receiver-A:1");
    auto replacementCable = replacement; replacementCable.transportKey = L"cable-new:255";
    replacementCable.via = L"USB / Bluetooth";
    current = resolver.Normalize({replacement, replacementCable});
    Check(current.size() == 1 && current[0].transportKey == replacementCable.transportKey,
          "the replacement cable should win the displayed result");
    Check(resolver.Replaced(identified, current), "a reused receiver slot must retire its old occupant even when USB wins");

    auto oldOnCable = identified; oldOnCable.transportKey = L"cable-old:255";
    resolver.Normalize({identified});
    current = resolver.Normalize({oldOnCable, fallback});
    Check(current.size() == 2 && current[1].key == fallback.transportKey,
          "an unidentified same-model replacement must not inherit the old device's unit ID");

    auto receiverA = fallback;
    auto receiverB = Device(L"logi:C547#2:1", L"receiver-B:1");
    auto before = resolver.Normalize({receiverA, receiverB});
    receiverB.key = L"logi:C547:1";
    auto after = resolver.Normalize({receiverB});
    Check(before[1].key == after[0].key && before[0].key != after[0].key,
          "receiver enumeration changes must not transfer another device's identity");

    auto sleeping = identified; sleeping.asleep = true; sleeping.percent = -1;
    current = resolver.Normalize({cable, sleeping});
    Check(current.size() == 1 && !current[0].asleep && current[0].percent == 48,
          "a stale receiver must not overwrite a fresh cable reading");
    auto offline = identified; offline.connected = false;
    Check(resolver.Normalize({offline, cable})[0].connected, "an offline path must not overwrite a live device");
    resolver.Normalize({});
    Check(!resolver.Replaced(identified, {}), "endpoint evidence must not survive into later polls");
    auto noEndpoint = identified; noEndpoint.transportKey.clear();
    Check(resolver.Normalize({noEndpoint})[0].key == identified.key, "a real unit ID must survive without endpoint metadata");
    std::puts("PASS: no stale duplicates; separate devices, re-pairing, receiver reorder and charging preserved");
}
