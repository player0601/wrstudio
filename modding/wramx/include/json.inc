/* ==========================================================================
 *  json.inc -- JSON (AMX Mod X 1.9 names). Values are handles: free each one
 *  you get (json_free), also the ones json_*_get_value returns. Setting or
 *  appending a value stores a copy. Paths: relative to the wramx folder.
 *  With dot_not, "a.b.c" walks into nested objects.
 * ========================================================================== */
#if defined _json_included
  #endinput
#endif
#define _json_included

const JSON:Invalid_JSON = JSON:-1;
const JSONType:JSONError   = JSONType:-1;
const JSONType:JSONNull    = JSONType:1;
const JSONType:JSONString  = JSONType:2;
const JSONType:JSONNumber  = JSONType:3;
const JSONType:JSONObject  = JSONType:4;
const JSONType:JSONArray   = JSONType:5;
const JSONType:JSONBoolean = JSONType:6;

native JSON:json_parse(const string[], bool:is_file = false, bool:with_comments = false);
native bool:json_equals(const JSON:value1, const JSON:value2);
native JSON:json_get_parent(const JSON:value);
native JSONType:json_get_type(const JSON:value);
native JSON:json_init_object();
native JSON:json_init_array();
native JSON:json_init_string(const value[]);
native JSON:json_init_number(value);
native JSON:json_init_real(Float:value);
native JSON:json_init_bool(bool:value);
native JSON:json_init_null();
native JSON:json_deep_copy(const JSON:value);
native bool:json_free(&JSON:handle);
native json_get_string(const JSON:value, buffer[], maxlen);
native json_get_number(const JSON:value);
native Float:json_get_real(const JSON:value);
native bool:json_get_bool(const JSON:value);

native JSON:json_array_get_value(const JSON:array, index);
native json_array_get_string(const JSON:array, index, buffer[], maxlen);
native json_array_get_number(const JSON:array, index);
native Float:json_array_get_real(const JSON:array, index);
native bool:json_array_get_bool(const JSON:array, index);
native json_array_get_count(const JSON:array);
native bool:json_array_replace_value(JSON:array, index, const JSON:value);
native bool:json_array_replace_string(JSON:array, index, const string[]);
native bool:json_array_replace_number(JSON:array, index, number);
native bool:json_array_replace_real(JSON:array, index, Float:number);
native bool:json_array_replace_bool(JSON:array, index, bool:boolean);
native bool:json_array_replace_null(JSON:array, index);
native bool:json_array_append_value(JSON:array, const JSON:value);
native bool:json_array_append_string(JSON:array, const string[]);
native bool:json_array_append_number(JSON:array, number);
native bool:json_array_append_real(JSON:array, Float:number);
native bool:json_array_append_bool(JSON:array, bool:boolean);
native bool:json_array_append_null(JSON:array);
native bool:json_array_remove(JSON:array, index);
native bool:json_array_clear(JSON:array);

native JSON:json_object_get_value(const JSON:object, const name[], bool:dot_not = false);
native json_object_get_string(const JSON:object, const name[], buffer[], maxlen, bool:dot_not = false);
native json_object_get_number(const JSON:object, const name[], bool:dot_not = false);
native Float:json_object_get_real(const JSON:object, const name[], bool:dot_not = false);
native bool:json_object_get_bool(const JSON:object, const name[], bool:dot_not = false);
native json_object_get_count(const JSON:object);
native json_object_get_name(const JSON:object, index, buffer[], maxlen);
native JSON:json_object_get_value_at(const JSON:object, index);
native bool:json_object_has_value(const JSON:object, const name[], JSONType:type = JSONError, bool:dot_not = false);
native bool:json_object_set_value(JSON:object, const name[], const JSON:value, bool:dot_not = false);
native bool:json_object_set_string(JSON:object, const name[], const string[], bool:dot_not = false);
native bool:json_object_set_number(JSON:object, const name[], number, bool:dot_not = false);
native bool:json_object_set_real(JSON:object, const name[], Float:number, bool:dot_not = false);
native bool:json_object_set_bool(JSON:object, const name[], bool:boolean, bool:dot_not = false);
native bool:json_object_set_null(JSON:object, const name[], bool:dot_not = false);
native bool:json_object_remove(JSON:object, const name[], bool:dot_not = false);
native bool:json_object_clear(JSON:object);

native json_serial_size(const JSON:value, bool:pretty = false, bool:null_byte = false);
native json_serial_to_string(const JSON:value, buffer[], maxlen, bool:pretty = false);
native bool:json_serial_to_file(const JSON:value, const file[], bool:pretty = false);
