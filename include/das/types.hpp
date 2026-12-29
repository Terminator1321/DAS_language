#pragma once

namespace das {
    enum class ValueType {
        INT,
        FLOAT,
        BOOL,
        STRING,
        NULL_TYPE,
        DYNAMIC,
        VOID,
        ERROR
    };
    const char* value_type_name(ValueType type);
}