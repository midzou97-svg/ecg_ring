#include "src/ecgplotwidget.h"
#include "src/ringconnection.h"
#include <QApplication>
#include <QBluetoothAddress>
#include <QBluetoothDeviceDiscoveryAgent>
#include <QBluetoothDeviceInfo>
#include <QDateTime>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

int main(int argc, char *argv[]) {
  QApplication app(argc, argv);

  QWidget window;
  window.setWindowTitle("Тест подключения к кольцу");
  window.resize(800, 600);

  auto *layout = new QVBoxLayout(&window);
  auto *buttons = new QHBoxLayout;

  auto *scanButton = new QPushButton("Поиск устройств", &window);
  auto *connectButton = new QPushButton("Подключиться", &window);
  auto *disconnectButton = new QPushButton("Отключиться", &window);
  auto *startButton = new QPushButton("Старт", &window);
  auto *stopButton = new QPushButton("Стоп", &window);

  buttons->addWidget(scanButton);
  buttons->addWidget(connectButton);
  buttons->addWidget(disconnectButton);
  buttons->addWidget(startButton);
  buttons->addWidget(stopButton);

  auto *deviceList = new QListWidget(&window);
  auto *log = new QPlainTextEdit(&window);
  log->setReadOnly(true);

  auto *plot = new EcgPlotWidget(&window);
  plot->setSampleRate(250.0);
  plot->setWindowSeconds(10.0);
  plot->setMinimumHeight(250);

  deviceList->setMaximumHeight(100);

  layout->addLayout(buttons);
  layout->addWidget(deviceList);
  layout->addWidget(plot, 3);
  layout->addWidget(log, 1);
  // layout->addWidget(deviceList);
  // layout->addWidget(log);

  auto appendLog = [log](const QString &text) {
    log->appendPlainText(QDateTime::currentDateTime().toString("HH:mm:ss.zzz") +
                         "  " + text);
  };

  auto *scanner = new QBluetoothDeviceDiscoveryAgent(&window);
  scanner->setLowEnergyDiscoveryTimeout(10000);

  auto *ring = new RingConnection(&window);
  QVector<QBluetoothDeviceInfo> devices;

  bool connecting = false;
  bool connected = false;

  QObject::connect(
      scanner, &QBluetoothDeviceDiscoveryAgent::deviceDiscovered, &window,
      [&](const QBluetoothDeviceInfo &info) {
        if (!(info.coreConfigurations() &
              QBluetoothDeviceInfo::LowEnergyCoreConfiguration)) {
          return;
        }

        for (const auto &existing : devices) {
          if (existing.address() == info.address())
            return;
        }

        devices.append(info);

        const QString name =
            info.name().isEmpty() ? QStringLiteral("(без имени)") : info.name();

        deviceList->addItem(QString("%1 | %2 | RSSI %3")
                                .arg(name)
                                .arg(info.address().toString())
                                .arg(info.rssi()));

        appendLog("Найдено: " + name + " " + info.address().toString());

        const auto manufacturerData = info.manufacturerData();
        for (auto it = manufacturerData.cbegin(); it != manufacturerData.cend();
             ++it) {
          appendLog(QString("  Manufacturer ID: 0x%1, data: %2")
                        .arg(it.key(), 4, 16, QLatin1Char('0'))
                        .arg(QString::fromLatin1(it.value().toHex(' '))));
        }
      });
  QObject::connect(ring, &RingConnection::ecgSampleReceived, plot,
                   &EcgPlotWidget::addSample);

  QObject::connect(startButton, &QPushButton::clicked, plot,
                   &EcgPlotWidget::clear);
  QObject::connect(scanner, &QBluetoothDeviceDiscoveryAgent::finished, &window,
                   [=]() {
                     appendLog("Поиск завершён");
                     scanButton->setEnabled(true);
                   });

  QObject::connect(scanner, &QBluetoothDeviceDiscoveryAgent::canceled, &window,
                   [=]() {
                     appendLog("Поиск остановлен");
                     scanButton->setEnabled(true);
                   });

  QObject::connect(scanner, &QBluetoothDeviceDiscoveryAgent::errorOccurred,
                   &window, [=](QBluetoothDeviceDiscoveryAgent::Error) {
                     appendLog("Ошибка поиска: " + scanner->errorString());
                     scanButton->setEnabled(true);
                   });

  QObject::connect(scanButton, &QPushButton::clicked, &window, [&]() {
    if (connecting || connected) {
      appendLog("Сначала отключитесь от устройства");
      return;
    }

    devices.clear();
    deviceList->clear();
    scanButton->setEnabled(false);
    appendLog("Запущен поиск BLE-устройств");

    scanner->start(QBluetoothDeviceDiscoveryAgent::LowEnergyMethod);
  });

  QObject::connect(connectButton, &QPushButton::clicked, &window, [&]() {
    if (connecting || connected) {
      appendLog("Подключение уже выполняется или установлено");
      return;
    }

    if (scanner->isActive()) {
      scanner->stop();
      appendLog("Поиск остановлен. Нажмите «Подключиться» ещё раз");
      return;
    }

    const int row = deviceList->currentRow();

    if (row < 0 || row >= devices.size()) {
      appendLog("Сначала выберите устройство в списке");
      return;
    }

    connecting = true;

    appendLog("Подключение к " + devices[row].name() + " " +
              devices[row].address().toString());

    ring->connectTo(devices[row]);
  });
  QObject::connect(ring, &RingConnection::logMessage, &window,
                   [appendLog](const QString &message) { appendLog(message); });

  QObject::connect(disconnectButton, &QPushButton::clicked, &window, [=]() {
    appendLog("Запрошено отключение");
    ring->disconnect();
  });

  QObject::connect(startButton, &QPushButton::clicked, &window, [=]() {
    appendLog("Старт получения данных");
    ring->startEcg();
  });
  QObject::connect(stopButton, &QPushButton::clicked, &window, [=]() {
    appendLog("Стоп получения данных");
    ring->stopEcg();
  });
  QObject::connect(ring, &RingConnection::connected, &window, [&]() {
    connecting = false;
    connected = true;
    appendLog("Кольцо: сигнал готовности от RingConnection");
  });

  QObject::connect(ring, &RingConnection::disconnected, &window, [&]() {
    connecting = false;
    connected = false;
    appendLog("Соединение разорвано");
  });

  QObject::connect(ring, &RingConnection::error, &window,
                   [&](const QString &message) {
                     connecting = false;
                     appendLog("Ошибка: " + message);
                   });

  QObject::connect(
      ring, &RingConnection::frameReceived, &window,
      [=](const RingProtocol::Frame &frame) {
        appendLog(
            QString("RX type=0x%1 payload=%2")
                .arg(RingProtocol::dataTypeOf(frame), 4, 16, QLatin1Char('0'))
                .arg(QString::fromLatin1(frame.payload.toHex(' '))));
      });

  window.show();
  return app.exec();
}