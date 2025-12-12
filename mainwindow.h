#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QImage>
#include <QFutureWatcher>
#include <vector>


QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private slots:
    void onRender();
    void onRenderFinished();

private:
    Ui::MainWindow *ui;
    QImage mandelbrotImage;
    QFutureWatcher<QImage> watcher;

    std::vector<double> threadTimes;

    // NEW: viewport
    double centerX = -0.75;
    double centerY = 0.0;
    double scale = 3.0 / 800.0;  // complex units per pixel

    // panning
    bool dragging = false;
    QPoint lastMouse;

    QImage renderMandelbrot(int width, int height, int threads);
};

#endif // MAINWINDOW_H
