#ifndef VARIABLE_H
#define VARIABLE_H

#include <cstdint>
#include <string>
#include <variant>
#include <QString>
#include <QDateTime>
#include <QByteArray>
#include "Protocol.h"

using VariableValue = std::variant<
    bool,
    int8_t,
    uint8_t,
    int16_t,
    uint16_t,
    int32_t,
    uint32_t,
    float,
    double,
    std::string
>;

struct Variable {
    uint16_t id{0};
    QString name;
    Protocol::DataType type{Protocol::DataType::Float};
    VariableValue value{0.0f};
    QDateTime lastUpdated{QDateTime::currentDateTime()};
    bool readOnly{false};

    // Formats value as user-friendly QString for display
    QString valueToString() const;

    // Helper functions for binary serialization/deserialization
    static QByteArray valueToBinary(Protocol::DataType type, const VariableValue& val);
    static VariableValue binaryToValue(Protocol::DataType type, const QByteArray& bytes, bool* ok = nullptr);
    static VariableValue stringToValue(Protocol::DataType type, const QString& str, bool* ok = nullptr);
};

#endif // VARIABLE_H
