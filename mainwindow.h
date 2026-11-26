#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <QMainWindow>
#include <QTcpSocket>
#include <QTimer>
#include <QByteArray>
#include <QVector>
#include <QGraphicsScene>

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;

    QTcpSocket socket;
    QTimer timer;

    QGraphicsScene *escena;

    QByteArray respuesta;

    QVector<QVector<double>> curvas;

    bool esperando = false;

    int direccionActual = 0;
    int equipoActual = 0;

    void conectar();
    void valores();
    void recibir();
    void combobox();
    void limpiar();
    void graficar();
};

#endif