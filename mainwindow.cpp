#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include <QtConcurrent/QtConcurrent>
#include <complex>
#include <chrono>
#include <QWheelEvent>
#include <QMouseEvent>

// ================================================================
// Constructor / Destructor
// ================================================================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    connect(ui->btnRender, &QPushButton::clicked,
            this, &MainWindow::onRender);

    connect(&watcher, &QFutureWatcher<QImage>::finished,
            this, &MainWindow::onRenderFinished);

    // ------------------------------------------------------------
    // Default zoom target: Seahorse Valley (beautiful infinite zoom)
    // ------------------------------------------------------------
    centerX = -0.743643887037151;
    centerY =  0.131825904205330;

    scale = 0.005;     // initial zoom level
    dragging = false;
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ================================================================
// Mouse WHEEL = Infinite zoom into SEA HORSE VALLEY
// ================================================================

void MainWindow::wheelEvent(QWheelEvent *event)
{
    if (mandelbrotImage.isNull())
        return;

    // Fixed-point zoom (fullscreen center)
    double steps = event->angleDelta().y() / 120.0;
    double zoom = pow(0.9, steps); // smooth infinite zoom

    scale *= zoom;

    onRender();
}

// ================================================================
// Mouse DRAG = Panning
// ================================================================

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        dragging = true;
        lastMouse = event->pos();
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (!dragging)
        return;

    QPoint delta = event->pos() - lastMouse;
    lastMouse = event->pos();

    centerX -= delta.x() * scale;
    centerY -= delta.y() * scale;

    onRender();
}
void MainWindow::mouseReleaseEvent(QMouseEvent *)
{
    dragging = false;
}

// ================================================================
// Render Button
// ================================================================

void MainWindow::onRender()
{
    int threads = ui->threadSpin->value();
    int width  = 800;
    int height = 600;

    mandelbrotImage = QImage(width, height, QImage::Format_RGB32);

    auto future = QtConcurrent::run([=]() {
        return renderMandelbrot(width, height, threads);
    });

    watcher.setFuture(future);
}

// ================================================================
// Rendering Finished
// ================================================================

void MainWindow::onRenderFinished()
{
    mandelbrotImage = watcher.result();
    ui->labelImage->setPixmap(QPixmap::fromImage(mandelbrotImage));

    ui->tableTimes->setRowCount(threadTimes.size());
    ui->tableTimes->setColumnCount(2);
    ui->tableTimes->setHorizontalHeaderLabels({"Thread", "Time (ms)"});

    for (int t = 0; t < threadTimes.size(); t++)
    {
        ui->tableTimes->setItem(t, 0, new QTableWidgetItem(QString::number(t)));
        ui->tableTimes->setItem(t, 1, new QTableWidgetItem(QString::number(threadTimes[t])));
    }
}

// ================================================================
// Mandelbrot Rendering (multi-threaded)
// With infinite zoom from centerX, centerY, scale
// ================================================================

QImage MainWindow::renderMandelbrot(int width, int height, int threads)
{
    QImage img(width, height, QImage::Format_RGB32);

    threadTimes.resize(threads);
    QList<QFuture<void>> tasks;

    int rowsPerThread = height / threads;

    auto worker = [&](int startY, int endY, int t)
    {
        auto start = std::chrono::high_resolution_clock::now();

        for (int y = startY; y < endY; y++)
        {
            for (int x = 0; x < width; x++)
            {
                // Convert pixel → complex plane using infinite zoom math
                double real = (x - width  / 2.0) * scale + centerX;
                double imag = (y - height / 2.0) * scale + centerY;

                std::complex<double> c(real, imag);
                std::complex<double> z = c;

                int iter = 0, maxIter = 1000;
                while (abs(z) < 2.0 && iter < maxIter) {
                    z = z * z + c;
                    iter++;
                }

                int color = iter == maxIter ? 0 : (iter * 255 / maxIter);
                img.setPixel(x, y, qRgb(color, color, color));
            }
        }

        auto end = std::chrono::high_resolution_clock::now();
        threadTimes[t] =
            std::chrono::duration<double, std::milli>(end - start).count();
    };

    for (int t = 0; t < threads; t++)
    {
        int y1 = t * rowsPerThread;
        int y2 = (t == threads - 1) ? height : y1 + rowsPerThread;

        tasks << QtConcurrent::run(worker, y1, y2, t);
    }

    for (auto &f : tasks)
        f.waitForFinished();

    return img;
}
