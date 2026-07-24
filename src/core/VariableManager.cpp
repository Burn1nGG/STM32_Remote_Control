#include "VariableManager.h"
#include "PacketBuilder.h"

VariableManager::VariableManager(QObject* parent)
    : QObject(parent)
{
    initializeDefaultVariables();
}

void VariableManager::initializeDefaultVariables() {
    m_table.clear();

    Variable v1;
    v1.id = 1; v1.name = "Voltage"; v1.type = Protocol::DataType::Float; v1.value = 12.45f; v1.readOnly = false;
    m_table.addOrUpdateVariable(v1);

    Variable v2;
    v2.id = 2; v2.name = "Current"; v2.type = Protocol::DataType::Float; v2.value = 1.20f; v2.readOnly = false;
    m_table.addOrUpdateVariable(v2);

    Variable v3;
    v3.id = 3; v3.name = "Relay"; v3.type = Protocol::DataType::Bool; v3.value = true; v3.readOnly = false;
    m_table.addOrUpdateVariable(v3);

    Variable v4;
    v4.id = 4; v4.name = "Temperature"; v4.type = Protocol::DataType::Float; v4.value = 33.10f; v4.readOnly = false;
    m_table.addOrUpdateVariable(v4);

    Variable v5;
    v5.id = 5; v5.name = "DeviceStatus"; v5.type = Protocol::DataType::String; v5.value = std::string("OPERATIONAL"); v5.readOnly = true;
    m_table.addOrUpdateVariable(v5);

    Variable v6;
    v6.id = 6; v6.name = "PWM_Frequency"; v6.type = Protocol::DataType::UInt16; v6.value = static_cast<uint16_t>(1000); v6.readOnly = false;
    m_table.addOrUpdateVariable(v6);
}

VariableTable& VariableManager::table() {
    return m_table;
}

const VariableTable& VariableManager::table() const {
    return m_table;
}

bool VariableManager::processPacket(const Protocol::Packet& packet) {
    if (packet.type != Protocol::PacketType::VARIABLE_UPDATE) {
        return false;
    }

    uint16_t varId = packet.varId;
    auto varOpt = m_table.getVariable(varId);
    if (!varOpt.has_value()) {
        emit errorOccurred(tr("Received update for unknown Variable ID=%1").arg(varId));
        return false;
    }

    Protocol::DataType dataType = varOpt->type;
    QByteArray rawBytes = packet.payload;

    // Check if payload includes type byte header
    if (!rawBytes.isEmpty() && static_cast<uint8_t>(rawBytes[0]) == static_cast<uint8_t>(dataType)) {
        rawBytes.remove(0, 1);
    }

    bool parseOk = false;
    VariableValue val = Variable::binaryToValue(dataType, rawBytes, &parseOk);
    if (!parseOk) {
        emit errorOccurred(tr("Failed to parse payload for Variable ID=%1").arg(varId));
        return false;
    }

    m_table.updateValue(varId, val);

    auto updatedVar = m_table.getVariable(varId);
    if (updatedVar.has_value()) {
        emit variableUpdated(varId, *updatedVar);
    }

    return true;
}

Protocol::Packet VariableManager::createWriteRequest(uint16_t varId, const QString& newStringValue, bool* ok) {
    if (ok) *ok = false;

    auto varOpt = m_table.getVariable(varId);
    if (!varOpt.has_value()) {
        emit errorOccurred(tr("Variable ID=%1 not found").arg(varId));
        return Protocol::Packet();
    }

    if (varOpt->readOnly) {
        emit errorOccurred(tr("Variable ID=%1 is Read-Only").arg(varId));
        return Protocol::Packet();
    }

    bool parseOk = false;
    VariableValue val = Variable::stringToValue(varOpt->type, newStringValue, &parseOk);
    if (!parseOk) {
        emit errorOccurred(tr("Invalid input string '%1' for type %2")
                           .arg(newStringValue).arg(Protocol::dataTypeToString(varOpt->type)));
        return Protocol::Packet();
    }

    QByteArray rawValueBytes = Variable::valueToBinary(varOpt->type, val);
    QByteArray payload;
    uint8_t typeByte = static_cast<uint8_t>(varOpt->type);
    payload.append(reinterpret_cast<const char*>(&typeByte), 1);
    payload.append(rawValueBytes);

    Protocol::Packet pkt;
    pkt.type = Protocol::PacketType::VARIABLE_WRITE;
    pkt.varId = varId;
    pkt.payload = payload;
    pkt.isValid = true;

    if (ok) *ok = true;
    return pkt;
}
