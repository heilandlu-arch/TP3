#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QGraphicsSimpleTextItem>
#include <QListWidget>
#include <QPushButton>
#include <QComboBox>
#include <QColor>
#include <QPen>
#include <QBrush>

quint16 crc16(QByteArray datos)
{
    quint16 crc = 0xFFFF;

    for (int i = 0; i < datos.size(); i++)
    {
        crc = crc ^ quint8(datos[i]);

        for (int j = 0; j < 8; j++)
        {
            if (crc & 1)
                crc = (crc >> 1) ^ 0xA001;
            else
                crc = crc >> 1;
        }
    }

    return crc;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    escena = new QGraphicsScene(this);
    ui->grafica_view->setScene(escena);

    if (ui->pp_le->text().isEmpty())
        ui->pp_le->setText("100");

    connect(ui->connect_boton, &QPushButton::clicked,
            this, &MainWindow::conectar);

    connect(ui->analizar_boton, &QPushButton::clicked,
            this, &MainWindow::valores);

    connect(ui->combobox, &QComboBox::currentTextChanged,
            this, &MainWindow::combobox);

    connect(&timer, &QTimer::timeout,
            this, &MainWindow::valores);

    connect(&socket, &QTcpSocket::readyRead,
            this, &MainWindow::recibir);

    connect(ui->update_boton, &QPushButton::clicked,
            this, &MainWindow::graficar);

    connect(ui->clear_boton, &QPushButton::clicked,
            this, &MainWindow::limpiar);

    combobox();
    graficar();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::conectar()
{
    QString ip = ui->ip_le->text();
    int puerto = ui->puerto_le->text().toInt();

    respuesta.clear();
    esperando = false;

    socket.connectToHost(ip, puerto);
}

void MainWindow::valores()
{
    if (socket.state() != QAbstractSocket::ConnectedState)
        return;

    if (esperando)
        return;

    int slave = ui->adress_le->text().toInt();
    int dato = ui->date_le->text().toInt();
    int count = ui->count_le->text().toInt();

    if (slave < 1 || slave > 247)
        return;

    if (count < 1 || count > 125)
        return;

    if (dato < 40001 || dato > 105536)
        return;

    int registro = dato - 40001;

    if (registro + count > 65536)
        return;

    if (count != curvas.size() ||
        dato != direccionActual ||
        slave != equipoActual)
    {
        direccionActual = dato;
        equipoActual = slave;

        curvas.clear();
        curvas.resize(count);

        limpiar();
    }

    QByteArray pedido;


    pedido.append(char(slave));
    pedido.append(char(3));


    pedido.append(char(registro >> 8));
    pedido.append(char(registro & 0xFF));

    pedido.append(char(count >> 8));
    pedido.append(char(count & 0xFF));

    quint16 crc = crc16(pedido);

    pedido.append(char(crc & 0xFF));
    pedido.append(char(crc >> 8));

    respuesta.clear();
    esperando = true;

    socket.write(pedido);
}

void MainWindow::recibir()
{
    respuesta.append(socket.readAll());

    if (!esperando)
    {
        respuesta.clear();
        return;
    }

    if (respuesta.size() < 3)
        return;

    int bytesDatos = quint8(respuesta[2]);
    int largo = bytesDatos + 5;

    if (quint8(respuesta[1]) == 0x83)
        largo = 5;

    if (respuesta.size() < largo)
        return;

    if (quint8(respuesta[0]) != equipoActual ||
        quint8(respuesta[1]) != 3 ||
        bytesDatos != curvas.size() * 2 ||
        crc16(respuesta.left(largo)) != 0)
    {
        respuesta.clear();
        esperando = false;
        return;
    }

    QString texto;

    for (int i = 0; i < curvas.size(); i++)
    {
        int alto = quint8(respuesta[3 + i * 2]);
        int bajo = quint8(respuesta[4 + i * 2]);


        int valor = (alto << 8) | bajo;

        curvas[i].append(valor);

        texto += QString::number(direccionActual + i);
        texto += ": ";
        texto += QString::number(valor);
        texto += "\n";
    }

    ui->valores_pte->setPlainText(texto);

    respuesta.clear();
    esperando = false;

    graficar();
}

void MainWindow::combobox()
{
    int opcion = ui->combobox->currentIndex();

    if (opcion == 0)
    {
        timer.start(1000);
    }
    else if (opcion == 1)
    {
        timer.start(5000);
    }
    else if (opcion == 2)
    {
        timer.stop();
    }
}

void MainWindow::limpiar()
{
    for (int i = 0; i < curvas.size(); i++)
        curvas[i].clear();

    ui->valores_pte->clear();

    graficar();
}

void MainWindow::graficar()
{
    int puntos = ui->pp_le->text().toInt();

    if (puntos < 1)
        return;

    escena->clear();
    escena->setSceneRect(0, 0, 750, 400);

    ui->leyenda_lw->clear();

    double mayor = 1;

    for (int i = 0; i < curvas.size(); i++)
    {
        while (curvas[i].size() > puntos)
            curvas[i].removeFirst();

        for (int j = 0; j < curvas[i].size(); j++)
        {
            if (curvas[i][j] > mayor)
                mayor = curvas[i][j];
        }
    }

    escena->addLine(60, 30, 60, 330);
    escena->addLine(60, 330, 660, 330);

    escena->addSimpleText("Valor")->setPos(5, 0);
    escena->addSimpleText("0")->setPos(20, 315);

    escena->addSimpleText(
              QString::number(mayor))->setPos(5, 25);

    escena->addSimpleText(
              "Lecturas: de la mas antigua a la mas reciente")
        ->setPos(130, 350);

    for (int i = 0; i < curvas.size(); i++)
    {
        QColor color =
            QColor::fromHsv((i * 137) % 360, 220, 180);

        QString nombre =
            "Registro " + QString::number(direccionActual + i);

        QListWidgetItem *item =
            new QListWidgetItem(nombre, ui->leyenda_lw);

        item->setForeground(QBrush(color));

        double xAnterior = 0;
        double yAnterior = 0;

        int intervalos = puntos - 1;

        if (intervalos < 1)
            intervalos = 1;

        for (int j = 0; j < curvas[i].size(); j++)
        {
            double x = 60 + j * 600.0 / intervalos;
            double y = 330 - curvas[i][j] * 300.0 / mayor;

            if (j > 0)
            {
                escena->addLine(
                    xAnterior, yAnterior,
                    x, y, QPen(color, 2));
            }

            escena->addEllipse(
                x - 2, y - 2, 4, 4,
                QPen(color), QBrush(color));

            xAnterior = x;
            yAnterior = y;
        }
    }

    ui->grafica_view->fitInView(
        escena->sceneRect(), Qt::KeepAspectRatio);
}