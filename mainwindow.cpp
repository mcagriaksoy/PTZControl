#include "mainwindow.h"
#include "./ui_mainwindow.h" // todo check why?

#include <QFileDialog>
#include <QMessageBox>
#include <QSerialPortInfo>
#include <QSettings>

static QString buildPelcoDPresetCommand(int addr, int cmd2, int presetId)
{
    const unsigned char a = static_cast<unsigned char>(addr & 0xFF);
    const unsigned char c2 = static_cast<unsigned char>(cmd2 & 0xFF);
    const unsigned char id = static_cast<unsigned char>(presetId & 0xFF);
    const unsigned char checksum = static_cast<unsigned char>((a + c2 + id) & 0xFF);
    return QString("%1%2%3%4%5%6%7")
        .arg(0xFF, 2, 16, QChar('0'))
        .arg(a, 2, 16, QChar('0'))
        .arg(0x00, 2, 16, QChar('0'))
        .arg(c2, 2, 16, QChar('0'))
        .arg(0x00, 2, 16, QChar('0'))
        .arg(id, 2, 16, QChar('0'))
        .arg(checksum, 2, 16, QChar('0'))
        .toUpper();
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    ui(new Ui::MainWindow),
    workerThread(nullptr),
    worker(nullptr)
{
    ui->setupUi(this);
    this->setFocusPolicy(Qt::StrongFocus);

    // SetIcon
    QIcon icon(":/img/icon.ico");
    this->setWindowIcon(icon);

    connect(ui->actionExit, &QAction::triggered, this, &MainWindow::close);
    connect(ui->actionSave_Config_As, &QAction::triggered, this, &MainWindow::on_saveConfigAsButton_clicked);
    connect(ui->actionSave, &QAction::triggered, this, &MainWindow::on_saveButton_clicked);
    connect(ui->actionAbout, &QAction::triggered, this, &MainWindow::on_aboutButton_clicked);
    connect(ui->actionCheck_Updates, &QAction::triggered, this, &MainWindow::on_checkUpdatesButton_clicked);
    connect(ui->actionAdvanced_View, &QAction::triggered, this, &MainWindow::on_advancedViewButton_clicked);
    connect(ui->actionHelp, &QAction::triggered, this, [this]() {
        const QString helpText =
            "<h3>PTZ Control Help</h3>"
            "<p><b>1. Connection:</b> Select a serial port and baudrate (default 9600), then click <b>START</b>.</p>"
            "<p><b>2. PT Movements:</b> Use the arrow buttons or enable <b>Keyboard Control</b> to move with arrow keys. "
            "Use the center button or <b>Stop Movement</b> to halt.</p>"
            "<p><b>3. Zoom / Focus:</b> Use <b>Zoom in/out</b> and <b>Focus near/far</b> buttons.</p>"
            "<p><b>4. Presets (Pelco-D):</b> Enable <b>PRESET functionality</b>, enter Camera Address (1–255) and "
            "Preset ID (1–255), then use <b>Set</b>, <b>Call</b>, or <b>Clear</b>.</p>"
            "<p><b>5. Configuration:</b> Save your settings to an <code>.ini</code> file via <b>File → Save / Save Config As</b>.</p>"
            "<p><b>Linux tip:</b> If permission is denied on <code>/dev/ttyUSB*</code>, run "
            "<code>sudo usermod -aG dialout $USER</code> and log in again.</p>"
            "<p>Documentation &amp; source: "
            "<a href=\"https://github.com/mcagriaksoy/PTZControl\">github.com/mcagriaksoy/PTZControl</a></p>";
        QMessageBox helpBox(this);
        helpBox.setWindowTitle("Help");
        helpBox.setIcon(QMessageBox::Information);
        helpBox.setTextFormat(Qt::RichText);
        helpBox.setText(helpText);
        helpBox.exec();
    });
     connect(ui->actionClear_cache, &QAction::triggered, this, [this]() { ui->textBrowser->clear(); });

    // PT Movements
    connect(ui->upButton, &QPushButton::clicked, this, [this]() { on_movement_handler("FF010008101029"); });
    connect(ui->downButton, &QPushButton::clicked, this, [this]() { on_movement_handler("FF010010101031"); });
    connect(ui->leftButton, &QPushButton::clicked, this, [this]() { on_movement_handler("FF010004121027"); });
    connect(ui->rightButton, &QPushButton::clicked, this, [this]() { on_movement_handler("FF010002132036"); });
    connect(ui->noneButton, &QPushButton::clicked, this, [this]() { on_movement_handler("FF010000000001"); });
    connect(ui->stopAllButton, &QPushButton::clicked, this, [this]() { on_movement_handler("FF010000000001"); });
    connect(ui->zoomInButton, &QPushButton::clicked, this, [this]() { on_movement_handler("FF010020000021"); });
    connect(ui->zoomOutButton, &QPushButton::clicked, this, [this]() { on_movement_handler("FF010040000041"); });
    connect(ui->focusInButton, &QPushButton::clicked, this, [this]() { on_movement_handler("FF010080000081"); });
    connect(ui->focusOutButton, &QPushButton::clicked, this, [this]() { on_movement_handler("FF010100000103"); });

    // Checkboxes
    connect(ui->keyboardCheckBox, &QCheckBox::stateChanged, this, &MainWindow::on_keyboard_handler);
    connect(ui->presetEnableCheckBox, &QCheckBox::stateChanged, this, &MainWindow::on_set_limit_handler);

    // Preset Commands (Pelco-D: Set=0x03, Clear=0x05, Call=0x07)
    connect(ui->presetSetButton, &QPushButton::clicked, this, [this]() {
        on_movement_handler(buildPelcoDPresetCommand(
            ui->cameraAddressSpinBox->value(), 0x03, ui->presetIdSpinBox->value()));
    });
    connect(ui->presetCallButton, &QPushButton::clicked, this, [this]() {
        on_movement_handler(buildPelcoDPresetCommand(
            ui->cameraAddressSpinBox->value(), 0x07, ui->presetIdSpinBox->value()));
    });
    connect(ui->presetClearButton, &QPushButton::clicked, this, [this]() {
        on_movement_handler(buildPelcoDPresetCommand(
            ui->cameraAddressSpinBox->value(), 0x05, ui->presetIdSpinBox->value()));
    });

    // Detect serial ports in beginning
    detectSerialPorts();
}

MainWindow::~MainWindow()
{
    // If worker thread is running, stop it
    if (workerThread) {
        workerThread->quit();
        workerThread->wait();
        delete workerThread;
    }
    delete ui;
}

void MainWindow::on_movement_handler(QString data)
{
    // Send data to COM port
    if (workerThread && worker) {
        QByteArray dataBytes = QByteArray::fromHex(data.toLatin1());
        QMetaObject::invokeMethod(worker, "writeDataToCom", Qt::QueuedConnection,
                                  Q_ARG(QByteArray, dataBytes));
        ui->textBrowser->append("Sent: " + data);
    }
}

void MainWindow::detectSerialPorts()
{
    QStringList portList;
    foreach (const QSerialPortInfo &info, QSerialPortInfo::availablePorts()) {
        portList << info.portName() + " - " + info.description();
    }

    if (portList.isEmpty()) {
        QMessageBox::information(this, "Serial Ports", "No serial ports available.");
    }

    // Put the list of ports in a combobox
    ui->PortComboBox->addItems(portList);
}

void MainWindow::on_connectButton_clicked()
{
    // Disable Stop button
    ui->stopButton->setEnabled(true);

    // Get the data from comboboxes
    // Extract port from all text detect COM text and extract port number
    QString port = ui->PortComboBox->currentText().split(" - ")[0];
    if (port.isEmpty()) {
        QMessageBox::warning(this, "Serial Port", "No serial port selected.");
        return;
    }
    QString baudrate = ui->BaudrateComboBox->currentText();

    // Start worker thread to listen to the COM port

    // If there is already a worker thread, delete it
    if (workerThread) {
        workerThread->quit();
        workerThread->wait();
        delete workerThread;
    }

    // Create a new worker thread
    workerThread = new QThread(this);
    worker = new SerialPortWorker(port, baudrate.toInt());
    worker->moveToThread(workerThread);

    // Connect signals and slots
    connect(workerThread, &QThread::started, worker, &SerialPortWorker::start);
    connect(workerThread, &QThread::finished, worker, &SerialPortWorker::deleteLater);

    connect(worker, &SerialPortWorker::errorOccurred, this, [this](const QString &error) {
        QMessageBox::critical(this, "Serial Port Error", error);
    });

    workerThread->start();

    ui->textBrowser->append("Connected to " + port + " with baudrate " + baudrate);

    // Enable the PT buttons
    ui->upButton->setEnabled(true);
    ui->downButton->setEnabled(true);
    ui->leftButton->setEnabled(true);
    ui->rightButton->setEnabled(true);
    ui->noneButton->setEnabled(true);

    // Set text on label with green color
    ui->statusLabel->setStyleSheet("QLabel { color : green; }");
    ui->statusLabel->setText("Connected!");

    // Disable Comboboxes
    ui->PortComboBox->setEnabled(false);
    ui->BaudrateComboBox->setEnabled(false);
}

void MainWindow::on_stopButton_clicked()
{
    // Enable Start button
    ui->connectButton->setEnabled(true);

    // Stop the COM port listener and worker thread
    if (workerThread) {
        workerThread->quit();
        workerThread->wait();
        delete workerThread;
        workerThread = nullptr;
        worker = nullptr;
    }
    // Set text on label with red color
    ui->statusLabel->setStyleSheet("QLabel { color : red; }");
    ui->statusLabel->setText("Not Connected Yet");

    // Disable the PT buttons
    ui->upButton->setEnabled(false);
    ui->downButton->setEnabled(false);
    ui->leftButton->setEnabled(false);
    ui->rightButton->setEnabled(false);
    ui->noneButton->setEnabled(false);

    // Enable Comboboxes
    ui->PortComboBox->setEnabled(true);
    ui->BaudrateComboBox->setEnabled(true);
}

void MainWindow::on_saveConfigAsButton_clicked()
{
    const QString path = QFileDialog::getSaveFileName(
        this, "Save Configuration As", currentConfigPath, "Config Files (*.ini);;All Files (*)");
    if (path.isEmpty()) {
        return;
    }
    currentConfigPath = path;
    on_saveButton_clicked();
}

void MainWindow::on_saveButton_clicked()
{
    if (currentConfigPath.isEmpty()) {
        on_saveConfigAsButton_clicked();
        return;
    }

    QSettings settings(currentConfigPath, QSettings::IniFormat);
    settings.setValue("serial/port", ui->PortComboBox->currentText().split(" - ")[0]);
    settings.setValue("serial/baudrate", ui->BaudrateComboBox->currentText());
    settings.setValue("controls/keyboard_enabled", ui->keyboardCheckBox->isChecked());
    settings.setValue("presets/enabled", ui->presetEnableCheckBox->isChecked());
    settings.setValue("presets/camera_address", ui->cameraAddressSpinBox->value());
    settings.setValue("presets/preset_id", ui->presetIdSpinBox->value());
    settings.sync();

    if (settings.status() != QSettings::NoError) {
        QMessageBox::warning(this, "Save Config", "Failed to save configuration file.");
        return;
    }
    ui->textBrowser->append("Config saved to: " + currentConfigPath);
}

void MainWindow::on_aboutButton_clicked()
{
    // Create a popup with information about the application
    QString aboutText = "<p>PTZ Control is a simple application to control PTZ cameras.</p>"
                        "<p>License: <a href=\"https://www.gnu.org/licenses/gpl-3.0.html\">GNU General Public License v3.0 (GPL-3.0)</a></p>"
                        "<p>This program comes with ABSOLUTELY NO WARRANTY.</p>"
                        "<p>Version: " + QString(APP_VERSION) + " </p>"
                        "<p>Copyright (C) 2024 Mehmet Cagri Aksoy "
                        "<a href=\"https://github.com/mcagriaksoy/PTZControl\">GitHub Repository</a></p>";
    QMessageBox::about(this, "About PTZ Control", aboutText);
}

void MainWindow::on_checkUpdatesButton_clicked()
{
    // Check for updates
    // Get hhtp request to the github page and check the latest version

    // Todo: Implement this feature

    QMessageBox::information(this, "Check Updates", "No updates available. ");
}

void MainWindow::on_advancedViewButton_clicked()
{
    // Show advanced view

    // Todo: Implement this feature

    QMessageBox::information(this, "Advanced View", "This feature is not available yet.");
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (!ui->keyboardCheckBox->isChecked()) {
        QMainWindow::keyPressEvent(event);
        return;
    }
    switch(event->key()) {
        case Qt::Key_Up:
            on_movement_handler("FF010008101029");
            break;
        case Qt::Key_Down:
            on_movement_handler("FF010010101031");
            break;
        case Qt::Key_Left:
            on_movement_handler("FF010004121027");
            break;
        case Qt::Key_Right:
            on_movement_handler("FF010002132036");
            break;
        default:
            QMainWindow::keyPressEvent(event);
            break;
    }
}

void MainWindow::on_keyboard_handler(void)
{
    // Enable or disable keyboard control
    if (ui->keyboardCheckBox->isChecked()) {
        // Enable keyboard control
        ui->textBrowser->append("Keyboard control enabled.");

        // Connect keyboard events

    } else {
        // Disable keyboard control
        ui->textBrowser->append("Keyboard control disabled.");
    }
}

void MainWindow::on_set_limit_handler(void)
{
    const bool enabled = ui->presetEnableCheckBox->isChecked();
    ui->cameraAddressSpinBox->setEnabled(enabled);
    ui->presetIdSpinBox->setEnabled(enabled);
    ui->presetSetButton->setEnabled(enabled);
    ui->presetCallButton->setEnabled(enabled);
    ui->presetClearButton->setEnabled(enabled);

    if (enabled) {
        ui->textBrowser->append("Preset control enabled.");
    } else {
        ui->textBrowser->append("Preset control disabled.");
    }
}
