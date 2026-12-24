// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

namespace hum::scenescript {

inline const char* prelude() {
    return R"js(
var inputs = {};
var uniforms = {};
var __hum = { set: {}, controls: {}, last: {}, ranges: {} };
function print() {}
function __humFlat(v) {
    if (typeof v === 'number' || typeof v === 'boolean') return [Number(v)];
    var out = [];
    if (Array.isArray(v)) {
        for (var i = 0; i < v.length && out.length < 4; ++i) out = out.concat(__humFlat(v[i]));
        return out.slice(0, 4);
    }
    if (v && typeof v === 'object') {
        var named = [['x', 'y', 'z', 'w'], ['r', 'g', 'b', 'a']];
        for (var n = 0; n < named.length && out.length === 0; ++n)
            for (var k = 0; k < 4; ++k)
                if (typeof v[named[n][k]] === 'number') out.push(v[named[n][k]]);
    }
    return out;
}
function setUniform(name) {
    var values = [];
    for (var i = 1; i < arguments.length; ++i) values = values.concat(__humFlat(arguments[i]));
    if (values.length > 0) __hum.set[name] = values.slice(0, 4);
}
function __humVector(values) {
    var v = values.slice(0, 4);
    var named = [['x', 'y', 'z', 'w'], ['r', 'g', 'b', 'a']];
    for (var n = 0; n < named.length; ++n)
        for (var k = 0; k < v.length; ++k) v[named[n][k]] = v[k];
    return v;
}
function __humTake(name, value) {
    var held = Array.isArray(value) ? __humVector(value) : value;
    inputs[name] = held;
    globalThis[name] = held;
}
var _click = __humVector([0, 0, 0, 0]);
var _mouse = __humVector([0, 0, 0, 0]);
var _muv = __humVector([0.5, 0.5]);
var _muvc = __humVector([0, 0]);
function setControl(name, value) {
    var values = __humFlat(value);
    if (values.length === 0) return;
    __hum.controls[name] = values;
    __humTake(name, values.length === 1 ? values[0] : values);
}
function setControlNormalized(name, value) {
    var range = __hum.ranges[name] || [0, 1];
    var values = __humFlat(value).map(function (x) { return range[0] + x * (range[1] - range[0]); });
    setControl(name, values.length === 1 ? values[0] : values);
}
function __humCall(f) {
    if (typeof f === 'function') f();
    else if (typeof globalThis[f] === 'function') globalThis[f]();
}
function __humNumber(v) { return Array.isArray(v) ? Number(v[0]) : Number(v); }
function onChange(name, f) {
    var now = JSON.stringify(inputs[name]);
    var key = 'change:' + name;
    if (key in __hum.last && __hum.last[key] !== now) __humCall(f);
    __hum.last[key] = now;
}
function onOffToOn(name, f) {
    var on = __humNumber(inputs[name]) > 0.5;
    var key = 'on:' + name;
    if (on && __hum.last[key] === false) __humCall(f);
    __hum.last[key] = on;
}
function __humStart(ranges, fresh) {
    __hum.ranges = ranges;
    for (var k in fresh) __humTake(k, fresh[k]);
}
function __humSetup() {
    if (typeof setup === 'function') setup();
}
function __humFrame(fresh, dt) {
    for (var k in fresh) __humTake(k, fresh[k]);
    __hum.set = {};
    __hum.controls = {};
    if (typeof update === 'function') update(dt);
    var out = {};
    for (var u in uniforms) {
        var flat = __humFlat(uniforms[u]);
        if (flat.length > 0) out[u] = flat.slice(0, 4);
    }
    for (var s in __hum.set) out[s] = __hum.set[s];
    return JSON.stringify({ uniforms: out, controls: __hum.controls });
}
)js";
}

}
