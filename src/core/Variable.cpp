#include "Variable.h"
#include "PacketBuilder.h"
#include <QtEndian>
#include <cstring>

QString Variable::valueToString() const {
    return std::visit([](auto&& arg) -> QString {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (std::is_same_v<T, bool>) {
            return arg ? "true" : "false";
        } else if constexpr (std::is_same_v<T, std::string>) {
            return QString::fromStdString(arg);
        } else if constexpr (std::is_floating_point_v<T>) {
            return QString::number(arg, 'f', 2);
        } else {
            return QString::number(arg);
        }
    }, value);
}

QByteArray Variable::valueToBinary(Protocol::DataType type, const VariableValue& val) {
    switch (type) {
        case Protocol::DataType::Bool:
            return PacketBuilder::packBool(std::get<bool>(val));
        case Protocol::DataType::Int8:
            return PacketBuilder::packInt8(std::get<int8_t>(val));
        case Protocol::DataType::UInt8:
            return PacketBuilder::packUInt8(std::get<uint8_t>(val));
        case Protocol::DataType::Int16:
            return PacketBuilder::packInt16(std::get<int16_t>(val));
        case Protocol::DataType::UInt16:
            return PacketBuilder::packUInt16(std::get<uint16_t>(val));
        case Protocol::DataType::Int32:
            return PacketBuilder::packInt32(std::get<int32_t>(val));
        case Protocol::DataType::UInt32:
            return PacketBuilder::packUInt32(std::get<uint32_t>(val));
        case Protocol::DataType::Float:
            return PacketBuilder::packFloat(std::get<float>(val));
        case Protocol::DataType::Double:
            return PacketBuilder::packDouble(std::get<double>(val));
        case Protocol::DataType::String:
            return PacketBuilder::packString(std::get<std::string>(val));
        default:
            return QByteArray();
    }
}

VariableValue Variable::binaryToValue(Protocol::DataType type, const QByteArray& bytes, bool* ok) {
    if (ok) *ok = true;

    try {
        switch (type) {
            case Protocol::DataType::Bool:
                if (bytes.size() < 1) { if (ok) *ok = false; return false; }
                return static_cast<bool>(bytes[0] != 0);

            case Protocol::DataType::Int8:
                if (bytes.size() < 1) { if (ok) *ok = false; return int8_t(0); }
                return static_cast<int8_t>(bytes[0]);

            case Protocol::DataType::UInt8:
                if (bytes.size() < 1) { if (ok) *ok = false; return uint8_t(0); }
                return static_cast<uint8_t>(bytes[0]);

            case Protocol::DataType::Int16: {
                if (bytes.size() < 2) { if (ok) *ok = false; return int16_t(0); }
                int16_t valBE = *reinterpret_cast<const int16_t*>(bytes.constData());
                return qFromBigEndian(valBE);
            }
            case Protocol::DataType::UInt16: {
                if (bytes.size() < 2) { if (ok) *ok = false; return uint16_t(0); }
                uint16_t valBE = *reinterpret_cast<const uint16_t*>(bytes.constData());
                return qFromBigEndian(valBE);
            }
            case Protocol::DataType::Int32: {
                if (bytes.size() < 4) { if (ok) *ok = false; return int32_t(0); }
                int32_t valBE = *reinterpret_cast<const int32_t*>(bytes.constData());
                return qFromBigEndian(valBE);
            }
            case Protocol::DataType::UInt32: {
                if (bytes.size() < 4) { if (ok) *ok = false; return uint32_t(0); }
                uint32_t valBE = *reinterpret_cast<const uint32_t*>(bytes.constData());
                return qFromBigEndian(valBE);
            }
            case Protocol::DataType::Float: {
                if (bytes.size() < 4) { if (ok) *ok = false; return 0.0f; }
                uint32_t bitsBE = *reinterpret_cast<const uint32_t*>(bytes.constData());
                uint32_t bits = qFromBigEndian(bitsBE);
                float val;
                std::memcpy(&val, &bits, sizeof(float));
                return val;
            }
            case Protocol::DataType::Double: {
                if (bytes.size() < 8) { if (ok) *ok = false; return 0.0; }
                uint64_t bitsBE = *reinterpret_cast<const uint64_t*>(bytes.constData());
                uint64_t bits = qFromBigEndian(bitsBE);
                double val;
                std::memcpy(&val, &bits, sizeof(double));
                return val;
            }
            case Protocol::DataType::String: {
                if (bytes.size() < 2) return std::string();
                uint16_t lenBE = *reinterpret_cast<const uint16_t*>(bytes.constData());
                uint16_t len = qFromBigEndian(lenBE);
                if (bytes.size() < 2 + len) { if (ok) *ok = false; return std::string(); }
                return std::string(bytes.constData() + 2, len);
            }
            default:
                if (ok) *ok = false;
                return 0.0f;
        }
    } catch (...) {
        if (ok) *ok = false;
        return 0.0f;
    }
}

VariableValue Variable::stringToValue(Protocol::DataType type, const QString& str, bool* ok) {
    if (ok) *ok = true;

    switch (type) {
        case Protocol::DataType::Bool: {
            QString trimmed = str.trimmed().toLower();
            if (trimmed == "true" || trimmed == "1" || trimmed == "yes") return true;
            if (trimmed == "false" || trimmed == "0" || trimmed == "no") return false;
            if (ok) *ok = false;
            return false;
        }
        case Protocol::DataType::Int8: {
            bool parseOk = false;
            int val = str.toInt(&parseOk);
            if (!parseOk || val < -128 || val > 127) { if (ok) *ok = false; return int8_t(0); }
            return static_cast<int8_t>(val);
        }
        case Protocol::DataType::UInt8: {
            bool parseOk = false;
            uint val = str.toUInt(&parseOk);
            if (!parseOk || val > 255) { if (ok) *ok = false; return uint8_t(0); }
            return static_cast<uint8_t>(val);
        }
        case Protocol::DataType::Int16: {
            bool parseOk = false;
            int val = str.toInt(&parseOk);
            if (!parseOk || val < -32768 || val > 32767) { if (ok) *ok = false; return int16_t(0); }
            return static_cast<int16_t>(val);
        }
        case Protocol::DataType::UInt16: {
            bool parseOk = false;
            uint val = str.toUInt(&parseOk);
            if (!parseOk || val > 65535) { if (ok) *ok = false; return uint16_t(0); }
            return static_cast<uint16_t>(val);
        }
        case Protocol::DataType::Int32: {
            bool parseOk = false;
            int val = str.toInt(&parseOk);
            if (!parseOk) { if (ok) *ok = false; return int32_t(0); }
            return static_cast<int32_t>(val);
        }
        case Protocol::DataType::UInt32: {
            bool parseOk = false;
            uint val = str.toUInt(&parseOk);
            if (!parseOk) { if (ok) *ok = false; return uint32_t(0); }
            return static_cast<uint32_t>(val);
        }
        case Protocol::DataType::Float: {
            bool parseOk = false;
            float val = str.toFloat(&parseOk);
            if (!parseOk) { if (ok) *ok = false; return 0.0f; }
            return val;
        }
        case Protocol::DataType::Double: {
            bool parseOk = false;
            double val = str.toDouble(&parseOk);
            if (!parseOk) { if (ok) *ok = false; return 0.0; }
            return val;
        }
        case Protocol::DataType::String:
            return str.toStdString();
        default:
            if (ok) *ok = false;
            return 0.0f;
    }
}
