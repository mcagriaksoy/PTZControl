#ifndef SERIALPORTWORKER_H
#define SERIALPORTWORKER_H

#include <QObject>
#include <QSerialPort>

class SerialPortWorker : public QObject
{
    Q_OBJECT

public:
    explicit SerialPortWorker(const QString &portName, int baudRate, QObject *parent = nullptr);
    ~SerialPortWorker();

public slots:
    void start();
    void stop();
    void writeDataToCom(const QByteArray &data);

signals:
    void errorOccurred(const QString &error);

private:
    QSerialPort *serialPort;
};

#endif // SERIALPORTWORKER_H