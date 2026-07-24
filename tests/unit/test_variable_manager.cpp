#include <QTest>
#include "VariableManager.h"

class TestVariableManager : public QObject {
    Q_OBJECT

private slots:
    void testDefaultVariables() {
        VariableManager mgr;
        QCOMPARE(mgr.table().count(), static_cast<size_t>(6));

        auto v1 = mgr.table().getVariable(1);
        QVERIFY(v1.has_value());
        QCOMPARE(v1->name, QString("Voltage"));
        QCOMPARE(v1->type, Protocol::DataType::Float);
    }

    void testVariantConversion() {
        bool ok = false;
        VariableValue valBool = Variable::stringToValue(Protocol::DataType::Bool, "true", &ok);
        QVERIFY(ok);
        QCOMPARE(std::get<bool>(valBool), true);

        VariableValue valFloat = Variable::stringToValue(Protocol::DataType::Float, "123.45", &ok);
        QVERIFY(ok);
        QCOMPARE(std::get<float>(valFloat), 123.45f);

        VariableValue valStr = Variable::stringToValue(Protocol::DataType::String, "Hello STM32", &ok);
        QVERIFY(ok);
        QCOMPARE(std::get<std::string>(valStr), std::string("Hello STM32"));
    }

    void testWriteRequestGeneration() {
        VariableManager mgr;
        bool ok = false;
        Protocol::Packet pkt = mgr.createWriteRequest(1, "14.80", &ok);
        QVERIFY(ok);
        QCOMPARE(pkt.varId, 1);
        QCOMPARE(static_cast<uint8_t>(pkt.type), static_cast<uint8_t>(Protocol::PacketType::VARIABLE_WRITE));
    }
};

QTEST_MAIN(TestVariableManager)
#include "test_variable_manager.moc"
