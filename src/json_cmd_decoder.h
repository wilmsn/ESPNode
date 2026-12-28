#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <functional>

using CmdCallback = std::function<void(const char* cmd, const char* val)>;

namespace espnode_json {

inline const char* stripKnownPrefix(const char* key) {
  if (strncmp(key, "sw_", 3) == 0) return key + 3;
  if (strncmp(key, "sens_", 5) == 0) return key + 5;
  return key;
}

inline void emitVariant(const String& cmd, JsonVariantConst v, const CmdCallback& cb) {
  if (v.is<const char*>()) {
    cb(cmd.c_str(), v.as<const char*>());
  } else if (v.is<bool>()) {
    cb(cmd.c_str(), v.as<bool>() ? "1" : "0");
  } else {
    String out;
    serializeJson(v, out);
    cb(cmd.c_str(), out.c_str());
  }
}

inline void walkObject(const String& prefix, JsonObjectConst obj, const CmdCallback& cb) {
  String base = prefix;
  if (obj["name"].is<const char*>()) {
    base = obj["name"].as<const char*>();
  }

  for (JsonPairConst kv : obj) {
    const char* k = kv.key().c_str();
    JsonVariantConst v = kv.value();

    // "name" dient nur als Basisname für Geschwisterfelder
    if (strcmp(k, "name") == 0) continue;

    String nextCmd;
    if (strcmp(k, "val") == 0 && base.length() > 0) {
      nextCmd = base;
    } else if (base.length() > 0) {
      nextCmd = base + "_" + k;
    } else {
      nextCmd = stripKnownPrefix(k);
    }

    if (v.is<JsonObjectConst>()) {
      walkObject(nextCmd, v.as<JsonObjectConst>(), cb);
    } else if (!v.isNull()) {
      emitVariant(nextCmd, v, cb);
    }
  }
}

inline bool decodeJsonCommands(const char* json, size_t len, const CmdCallback& cb) {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, json, len);
  if (err || !doc.is<JsonObjectConst>()) {
    return false;
  }
  walkObject("", doc.as<JsonObjectConst>(), cb);
  return true;
}

}  // namespace espnode_json
