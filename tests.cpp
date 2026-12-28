// Checks that the store works. Run it after every change.
#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include "store.h"
using namespace std;

int failed = 0;

void check(bool passed, const string& name) {
    cout << (passed ? "PASS  " : "FAIL  ") << name << "\n";
    if (!passed) failed++;
}

void waitMs(int ms) { this_thread::sleep_for(chrono::milliseconds(ms)); }

void testBasics() {
    Store s;
    check(s.get("Mom") == "(nil)", "a missing key gives (nil)");
    check(s.count() == 0, "asking for a missing key does not create it");

    s.set("Mom", "98765");
    check(s.get("Mom") == "98765", "SET then GET gives the value back");

    s.set("Mom", "11111");
    check(s.get("Mom") == "11111", "a second SET replaces the value");
    check(s.count() == 1, "replacing a value does not add a key");

    s.del("Mom");
    check(s.get("Mom") == "(nil)", "a deleted key is gone");
}

void testExpiry() {
    Store s;
    s.set("otp", "4821");
    check(s.ttl("otp") == -1, "a new key never expires");
    check(s.ttl("nope") == -2, "TTL of a missing key is -2");
    check(!s.expire("nope", 5), "EXPIRE on a missing key fails");

    s.set("Mom", "98765");
    s.set("unread", "1");
    s.set("renewed", "old");
    s.expire("otp", 1);
    s.expire("unread", 1);
    s.expire("renewed", 1);
    s.set("renewed", "new");
    check(s.get("otp") == "4821", "a key works before it expires");

    waitMs(1100);
    check(s.get("otp") == "(nil)", "a key is gone after it expires");
    check(s.get("Mom") == "98765", "other keys are not affected");
    check(s.get("renewed") == "new", "SET clears the old expiry");
    check(s.count() == 2, "COUNT ignores an expired key nobody asked for");
}

void testSizeLimit() {
    Store s(2);
    s.set("a", "1");
    s.set("b", "2");
    s.get("a");  // now b is the least recently used
    s.set("c", "3");
    check(s.count() == 2, "the store never goes over its limit");
    check(s.get("b") == "(nil)", "the least recently used key is removed");
    check(s.get("a") == "1", "a key that was just read is kept");

    s.set("c", "33");  // c exists, so nothing should be removed
    check(s.get("a") == "1" && s.get("c") == "33", "replacing a value removes nothing");

    s.set("a", "11");  // using SET also counts as using the key
    s.set("d", "4");
    check(s.get("a") == "11" && s.get("c") == "(nil)", "SET marks a key as used");

    s.del("a");
    s.set("e", "5");
    check(s.get("d") == "4" && s.get("e") == "5", "deleting a key frees its place");

    Store one(1);
    one.set("x", "1");
    one.set("y", "2");
    check(one.get("x") == "(nil)" && one.get("y") == "2", "a limit of 1 works");
}

int main() {
    testBasics();
    testExpiry();
    testSizeLimit();
    if (failed == 0) cout << "\nAll tests passed\n";
    else cout << "\n" << failed << " test(s) failed\n";
    return failed == 0 ? 0 : 1;
}
