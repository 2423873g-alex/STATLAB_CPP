#include <QStyle>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QTextEdit>
#include <QDialog>
#include <QStringList>
#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QRadioButton>
#include <QButtonGroup>
#include <QGridLayout>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QShortcut>
#include <QKeySequence>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>
#include <QComboBox>
#include <QTabBar>
#include <QListWidget>
#include <QScrollArea>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QVector>
#include <QPainter>
#include <QPaintEvent>
#include <algorithm>
#include <cmath>


class GraficaCanvas : public QWidget
{
public:
    QVector<double> x, y;
    int tipo = 0;

    explicit GraficaCanvas(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumHeight(340);
        setStyleSheet("background:white; border:1px solid #d9e4e6; border-radius:12px;");
    }

    void actualizar(const QVector<double> &datosX,
                    const QVector<double> &datosY, int modo)
    {
        x = datosX;
        y = datosY;
        tipo = modo;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), Qt::white);

        QRect area = rect().adjusted(65, 35, -30, -55);
        p.setPen(QColor("#647783"));
        p.drawLine(area.bottomLeft(), area.bottomRight());
        p.drawLine(area.bottomLeft(), area.topLeft());

        if (x.isEmpty()) {
            p.setPen(QColor("#647783"));
            p.drawText(area, Qt::AlignCenter,
                       "No hay suficientes datos numericos para graficar.");
            return;
        }

        if (tipo == 0) {
            int bins = qBound(3, static_cast<int>(std::sqrt(x.size())) + 1, 10);
            double minimo = *std::min_element(x.begin(), x.end());
            double maximo = *std::max_element(x.begin(), x.end());
            if (minimo == maximo) maximo = minimo + 1.0;

            QVector<int> frecuencias(bins, 0);
            for (double v : x) {
                int b = static_cast<int>((v - minimo) / (maximo - minimo) * bins);
                if (b == bins) b--;
                if (b >= 0 && b < bins) frecuencias[b]++;
            }

            int maxF = *std::max_element(frecuencias.begin(), frecuencias.end());
            if (maxF < 1) maxF = 1;
            double ancho = static_cast<double>(area.width()) / bins;

            for (int i = 0; i < bins; ++i) {
                double alto = static_cast<double>(frecuencias[i]) / maxF * area.height();
                QRectF barra(area.left() + i * ancho + 2,
                             area.bottom() - alto,
                             ancho - 4, alto);
                p.setPen(Qt::NoPen);
                p.setBrush(QColor("#159a91"));
                p.drawRoundedRect(barra, 4, 4);
                p.setPen(QColor("#334b55"));
                p.drawText(QRectF(barra.left(), barra.top() - 23,
                                  barra.width(), 20),
                           Qt::AlignCenter, QString::number(frecuencias[i]));
            }
            p.drawText(QRect(area.left(), area.bottom() + 20,
                             area.width(), 25),
                       Qt::AlignCenter, "Intervalos de valores");
            p.save();
            p.translate(18, area.center().y());
            p.rotate(-90);
            p.drawText(QRect(-area.height()/2, -12, area.height(), 24),
                       Qt::AlignCenter, "Frecuencia");
            p.restore();
        }
        else if (tipo == 1) {
            QVector<double> v = x;
            std::sort(v.begin(), v.end());
            auto cuant = [&v](double q) {
                double pos = q * (v.size() - 1);
                int a = static_cast<int>(pos);
                int b = qMin(a + 1, v.size() - 1);
                return v[a] + (pos - a) * (v[b] - v[a]);
            };

            double minimo = v.first(), maximo = v.last();
            double q1 = cuant(0.25), med = cuant(0.50), q3 = cuant(0.75);
            if (minimo == maximo) maximo = minimo + 1.0;

            auto px = [&](double val) {
                return area.left() + (val - minimo) /
                       (maximo - minimo) * area.width();
            };

            int cy = area.center().y();
            p.setPen(QPen(QColor("#159a91"), 3));
            p.drawLine(QPointF(px(minimo), cy), QPointF(px(q1), cy));
            p.drawLine(QPointF(px(q3), cy), QPointF(px(maximo), cy));
            p.drawLine(QPointF(px(minimo), cy - 12), QPointF(px(minimo), cy + 12));
            p.drawLine(QPointF(px(maximo), cy - 12), QPointF(px(maximo), cy + 12));

            p.setBrush(QColor("#d9eeea"));
            p.drawRect(QRectF(px(q1), cy - 35, px(q3) - px(q1), 70));
            p.setPen(QPen(QColor("#7655c9"), 3));
            p.drawLine(QPointF(px(med), cy - 35), QPointF(px(med), cy + 35));

            p.setPen(QColor("#334b55"));
            p.drawText(QRect(area.left(), area.bottom() + 20,
                             area.width(), 25),
                       Qt::AlignCenter,
                       QString("Min: %1    Q1: %2    Mediana: %3    Q3: %4    Max: %5")
                       .arg(v.first()).arg(q1).arg(med).arg(q3).arg(v.last()));
        }
        else {
            if (y.isEmpty()) {
                p.drawText(area, Qt::AlignCenter,
                           "Selecciona dos variables numericas.");
                return;
            }

            double minX = *std::min_element(x.begin(), x.end());
            double maxX = *std::max_element(x.begin(), x.end());
            double minY = *std::min_element(y.begin(), y.end());
            double maxY = *std::max_element(y.begin(), y.end());

            if (minX == maxX) { minX -= 0.5; maxX += 0.5; }
            if (minY == maxY) { minY -= 0.5; maxY += 0.5; }

            auto px = [&](double v) {
                return area.left() + (v - minX) /
                       (maxX - minX) * area.width();
            };
            auto py = [&](double v) {
                return area.bottom() - (v - minY) /
                       (maxY - minY) * area.height();
            };

            p.setPen(QColor("#334b55"));
            p.drawText(QRect(area.left(), area.bottom() + 20,
                             area.width(), 25), Qt::AlignCenter, "Variable X");

            if (tipo == 2) {
                for (int i = 0; i < x.size(); ++i) {
                    p.setPen(Qt::NoPen);
                    p.setBrush(QColor("#7655c9"));
                    p.drawEllipse(QPointF(px(x[i]), py(y[i])), 5, 5);
                }
            }
else if (tipo == 3) {
    double mx = 0, my = 0;

    for (int i = 0; i < x.size(); ++i) {
        mx += x[i];
        my += y[i];
    }

    mx /= x.size();
    my /= y.size();

    double num = 0, den = 0;

    for (int i = 0; i < x.size(); ++i) {
        num += (x[i] - mx) * (y[i] - my);
        den += (x[i] - mx) * (x[i] - mx);
    }

    if (den == 0) {
        p.drawText(area, Qt::AlignCenter,
                   "No se puede calcular la regresion lineal.");
        return;
    }

    double b = num / den;
    double a = my - b * mx;

    double ssTotal = 0;
    double ssError = 0;

    for (int i = 0; i < x.size(); ++i) {
        double prediccion = a + b * x[i];
        ssTotal += (y[i] - my) * (y[i] - my);
        ssError += (y[i] - prediccion) * (y[i] - prediccion);
    }

    double r2 = ssTotal > 0 ? 1.0 - ssError / ssTotal : 1.0;

    p.setPen(QPen(QColor("#e05252"), 3));
    p.drawLine(QPointF(px(minX), py(a + b * minX)),
               QPointF(px(maxX), py(a + b * maxX)));

    for (int i = 0; i < x.size(); ++i) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#159a91"));
        p.drawEllipse(QPointF(px(x[i]), py(y[i])), 5, 5);
    }

    p.setPen(QColor("#172b36"));
    p.setFont(QFont("Arial", 10, QFont::Bold));

    QString ecuacion = QString("Ecuacion: y = %1 %2 %3x")
        .arg(a, 0, 'f', 3)
        .arg(b >= 0 ? "+" : "-")
        .arg(std::abs(b), 0, 'f', 3);

    p.drawText(QRect(75, 5, width() - 100, 22),
               Qt::AlignLeft, ecuacion);

    p.setFont(QFont("Arial", 9));
    p.drawText(QRect(75, 27, width() - 100, 20),
        Qt::AlignLeft,
        QString("Pendiente: %1   Intercepto: %2   R2: %3")
        .arg(b, 0, 'f', 4)
        .arg(a, 0, 'f', 4)
        .arg(r2, 0, 'f', 4));
}
            else if (tipo == 4) {
                int k = qMin(3, x.size());
                QVector<double> cx, cy;
                QVector<int> grupo(x.size(), 0);

                for (int j = 0; j < k; ++j) {
                    int indice = j * (x.size() - 1) / qMax(1, k - 1);
                    cx.append(x[indice]);
                    cy.append(y[indice]);
                }

                for (int vuelta = 0; vuelta < 40; ++vuelta) {
                    QVector<double> sx(k, 0), sy(k, 0);
                    QVector<int> cuenta(k, 0);

                    for (int i = 0; i < x.size(); ++i) {
                        double mejor = 1e300;
                        int elegido = 0;

                        for (int j = 0; j < k; ++j) {
                            double dx = x[i] - cx[j];
                            double dy = y[i] - cy[j];
                            double distancia = dx * dx + dy * dy;
                            if (distancia < mejor) {
                                mejor = distancia;
                                elegido = j;
                            }
                        }

                        grupo[i] = elegido;
                        sx[elegido] += x[i];
                        sy[elegido] += y[i];
                        cuenta[elegido]++;
                    }

                    for (int j = 0; j < k; ++j) {
                        if (cuenta[j] > 0) {
                            cx[j] = sx[j] / cuenta[j];
                            cy[j] = sy[j] / cuenta[j];
                        }
                    }
                }

                QVector<QColor> colores = {
                    QColor("#159a91"), QColor("#14a99b"), QColor("#e08b3e")
                };

                for (int i = 0; i < x.size(); ++i) {
                    p.setPen(Qt::NoPen);
                    p.setBrush(colores[grupo[i]]);
                    p.drawEllipse(QPointF(px(x[i]), py(y[i])), 6, 6);
                }

                for (int j = 0; j < k; ++j) {
                    p.setPen(QPen(colores[j], 2));
                    p.setBrush(Qt::white);
                    p.drawEllipse(QPointF(px(cx[j]), py(cy[j])), 9, 9);
                }
            }

            p.save();
            p.translate(18, area.center().y());
            p.rotate(-90);
            p.drawText(QRect(-area.height()/2, -12, area.height(), 24),
                       Qt::AlignCenter, "Variable Y");
            p.restore();
        }
    }
};


QWidget* crearPagina(QString titulo, QString descripcion, QString contenido)
{
    QWidget *pagina = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(pagina);
    layout->setContentsMargins(30, 25, 30, 25);
    layout->setSpacing(18);

    QLabel *encabezado = new QLabel(titulo);
    encabezado->setStyleSheet(
        "font-size:25px; font-weight:bold; color:#172b36;");

    QLabel *subtitulo = new QLabel(descripcion);
    subtitulo->setStyleSheet("font-size:13px; color:#647783;");

    QLabel *panel = new QLabel(contenido);
    panel->setWordWrap(true);
    panel->setAlignment(Qt::AlignCenter);
    panel->setMinimumHeight(220);
    panel->setStyleSheet(
        "background:white; border:1px solid #d7e5e4;"
        "border-radius:12px; padding:25px;"
        "font-size:16px; color:#334b55;");

    layout->addWidget(encabezado);
    layout->addWidget(subtitulo);
    layout->addWidget(panel);
    layout->addStretch();

    return pagina;
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QMainWindow ventana;
    ventana.setWindowTitle("STATLAB C++");
    ventana.resize(1050, 700);
    ventana.setMinimumSize(760, 560);

    QWidget *central = new QWidget;
    QHBoxLayout *principal = new QHBoxLayout(central);
    principal->setContentsMargins(0, 0, 0, 0);
    principal->setSpacing(0);

    // MENU LATERAL
    QWidget *menu = new QWidget;
menu->setMinimumWidth(155);
menu->setMaximumWidth(205);
menu->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    menu->setStyleSheet("background:#172b36;");

    QVBoxLayout *menuLayout = new QVBoxLayout(menu);
    menuLayout->setContentsMargins(12, 18, 12, 15);
    menuLayout->setSpacing(8);

    QLabel *logo = new QLabel("▥  STATLAB C++");
    logo->setStyleSheet(
        "color:white; font-size:20px; font-weight:bold;"
        "padding:10px 4px 22px 4px;");
    menuLayout->addWidget(logo);

    QStringList nombres = {
        "⌂   Inicio",
        "▦   Mis Datos",
        "▤   Centro de Resultados",
        "⚡   Analizar Todo",
        "▣   Análisis Individual",
        "★   Conceptos (14)",
        "▥   Gráficas",
        "</>  Código Fuente",
        "⚙   Configuración"
    };

    QStackedWidget *vistas = new QStackedWidget;
    QVector<QPushButton*> botones;

    for (int i = 0; i < nombres.size(); i++) {
        QPushButton *boton = new QPushButton(nombres[i]);
        boton->setCursor(Qt::PointingHandCursor);
        boton->setMinimumHeight(39);
        boton->setStyleSheet(
            "QPushButton { color:white; text-align:left;"
            "padding:9px; border:0; border-radius:7px;"
            "font-size:13px; }"
            "QPushButton:hover { background:#214b53; }"
            "QPushButton:checked { background:#168d86;"
            "font-weight:bold; }");
        boton->setCheckable(true);

        menuLayout->addWidget(boton);
        botones.append(boton);

        QObject::connect(boton, &QPushButton::clicked,
                         [&, i]() {
            vistas->setCurrentIndex(i);
            for (int j = 0; j < botones.size(); j++)
                botones[j]->setChecked(j == i);
        });
    }

    menuLayout->addStretch();



    // VISTA 1: INICIO
    QWidget *inicio = new QWidget;
   QVBoxLayout *inicioLayout = new QVBoxLayout(inicio);
   inicioLayout->setContentsMargins(30, 28, 30, 25);
   inicioLayout->setSpacing(18);

   // PORTADA PRINCIPAL
   QWidget *portada = new QWidget;
   portada->setMinimumHeight(285);
   portada->setStyleSheet(
       "background:#123744; border:0; border-radius:18px;");

   QHBoxLayout *portadaLayout = new QHBoxLayout(portada);
   portadaLayout->setContentsMargins(30, 25, 30, 25);
   portadaLayout->setSpacing(25);

   QVBoxLayout *textoPortada = new QVBoxLayout;
   textoPortada->setSpacing(12);

   QLabel *etiquetaProyecto = new QLabel("PROYECTO ACADÉMICO");
   etiquetaProyecto->setStyleSheet(
       "color:#8ce2d5; background:#20515b; border:0;"
       "border-radius:8px; padding:7px 12px;"
       "font-size:11px; font-weight:bold;");
   etiquetaProyecto->setMaximumWidth(165);

   QLabel *tituloPortada = new QLabel("STATLAB C++");
   tituloPortada->setStyleSheet(
       "color:white; font-size:30px; font-weight:bold;"
       "background:transparent; border:0;");

   QLabel *frasePortada = new QLabel(
       "La estadística cobra vida\na través de tus datos.");
   frasePortada->setWordWrap(true);
   frasePortada->setStyleSheet(
       "color:white; font-size:23px; font-weight:bold;"
       "background:transparent; border:0;");

   QLabel *subtituloPortada = new QLabel(
       "Analiza  ·  Calcula  ·  Comprende  ·  Visualiza");
   subtituloPortada->setWordWrap(true);
   subtituloPortada->setStyleSheet(
       "color:#a9d9d5; font-size:13px;"
       "background:transparent; border:0;");

   QPushButton *comenzar = new QPushButton("¡Comenzar!");
   comenzar->setCursor(Qt::PointingHandCursor);
   comenzar->setFixedSize(155, 42);
   comenzar->setStyleSheet(
       "QPushButton { background:#8064c5; color:white;"
       "font-size:14px; font-weight:bold; border:0;"
       "border-radius:9px; }"
       "QPushButton:hover { background:#6c51ae; }");

   textoPortada->addWidget(etiquetaProyecto, 0, Qt::AlignLeft);
   textoPortada->addWidget(tituloPortada);
   textoPortada->addWidget(frasePortada);
   textoPortada->addWidget(subtituloPortada);
   textoPortada->addSpacing(5);
   textoPortada->addWidget(comenzar, 0, Qt::AlignLeft);
   textoPortada->addStretch();

   // GRAFICO DECORATIVO
   QWidget *graficaDecorativa = new QWidget;
   graficaDecorativa->setMinimumWidth(230);
   graficaDecorativa->setMaximumWidth(280);
   graficaDecorativa->setStyleSheet(
       "background:#1a4652; border:1px solid #32616a;"
       "border-radius:15px;");

   QVBoxLayout *graficaLayout = new QVBoxLayout(graficaDecorativa);
   graficaLayout->setContentsMargins(18, 18, 18, 18);
   graficaLayout->setSpacing(12);

   QLabel *tituloGrafica = new QLabel("VISUALIZA TUS DATOS");
   tituloGrafica->setStyleSheet(
       "color:#b5e9df; font-size:11px; font-weight:bold;"
       "background:transparent; border:0;");

   QHBoxLayout *barrasLayout = new QHBoxLayout;
   barrasLayout->setSpacing(12);
   barrasLayout->setContentsMargins(8, 5, 8, 5);

   QWidget *barra1 = new QWidget;
   barra1->setFixedSize(25, 55);
   barra1->setStyleSheet("background:#43c6b5; border:0; border-radius:5px;");

   QWidget *barra2 = new QWidget;
   barra2->setFixedSize(25, 85);
   barra2->setStyleSheet("background:#8064c5; border:0; border-radius:5px;");

   QWidget *barra3 = new QWidget;
   barra3->setFixedSize(25, 68);
   barra3->setStyleSheet("background:#43c6b5; border:0; border-radius:5px;");

   QWidget *barra4 = new QWidget;
   barra4->setFixedSize(25, 112);
   barra4->setStyleSheet("background:#8064c5; border:0; border-radius:5px;");

   QWidget *barra5 = new QWidget;
   barra5->setFixedSize(25, 94);
   barra5->setStyleSheet("background:#43c6b5; border:0; border-radius:5px;");

   barrasLayout->addStretch();
   barrasLayout->addWidget(barra1, 0, Qt::AlignBottom);
   barrasLayout->addWidget(barra2, 0, Qt::AlignBottom);
   barrasLayout->addWidget(barra3, 0, Qt::AlignBottom);
   barrasLayout->addWidget(barra4, 0, Qt::AlignBottom);
   barrasLayout->addWidget(barra5, 0, Qt::AlignBottom);
   barrasLayout->addStretch();

   QLabel *tendencia = new QLabel("↗");
   tendencia->setAlignment(Qt::AlignCenter);
   tendencia->setStyleSheet(
       "color:#8ce2d5; font-size:39px; font-weight:bold;"
       "background:transparent; border:0;");

   QLabel *pieGrafica = new QLabel(
       "Datos  •  Estadística  •  Resultados");
   pieGrafica->setAlignment(Qt::AlignCenter);
   pieGrafica->setStyleSheet(
       "color:#a9d9d5; font-size:10px;"
       "background:transparent; border:0;");

   graficaLayout->addWidget(tituloGrafica);
   graficaLayout->addLayout(barrasLayout, 1);
   graficaLayout->addWidget(tendencia);
   graficaLayout->addWidget(pieGrafica);

   portadaLayout->addLayout(textoPortada, 3);
   portadaLayout->addWidget(graficaDecorativa, 2);

   // TARJETAS INFORMATIVAS
   QHBoxLayout *bloquesInfo = new QHBoxLayout;
   bloquesInfo->setSpacing(16);

   QWidget *panelHerramienta = new QWidget;
   panelHerramienta->setStyleSheet(
       "background:white; border:1px solid #dce7e8;"
       "border-radius:14px;");

   QHBoxLayout *herramientaLayout = new QHBoxLayout(panelHerramienta);
   herramientaLayout->setContentsMargins(19, 18, 19, 18);
   herramientaLayout->setSpacing(14);

   QLabel *iconoHerramienta = new QLabel("🎓");
   iconoHerramienta->setStyleSheet(
       "font-size:31px; background:transparent; border:0;");
   iconoHerramienta->setAlignment(Qt::AlignTop);

   QVBoxLayout *contenidoHerramienta = new QVBoxLayout;
   contenidoHerramienta->setSpacing(9);

   QLabel *tituloHerramienta = new QLabel("¿Qué es STATLAB?");
   tituloHerramienta->setStyleSheet(
       "font-size:16px; font-weight:bold; color:#168d86;"
       "background:transparent; border:0;");

   QLabel *textoHerramienta = new QLabel(
       "STATLAB C++ es una herramienta interactiva desarrollada "
       "como proyecto académico de Probabilidad y Estadística.\n\n"
       "Permite organizar datos, calcular medidas estadísticas, "
       "estudiar relaciones entre variables y crear gráficas "
       "para comprender mejor los conceptos vistos en clase.");
   textoHerramienta->setWordWrap(true);
   textoHerramienta->setStyleSheet(
       "font-size:12px; color:#52636a;"
       "background:transparent; border:0;");

   contenidoHerramienta->addWidget(tituloHerramienta);
   contenidoHerramienta->addWidget(textoHerramienta);
   contenidoHerramienta->addStretch();

   herramientaLayout->addWidget(iconoHerramienta);
   herramientaLayout->addLayout(contenidoHerramienta, 1);

   QWidget *panelVision = new QWidget;
   panelVision->setStyleSheet(
       "background:#f0f2fa; border:1px solid #e0def0;"
       "border-radius:14px;");

   QHBoxLayout *visionLayout = new QHBoxLayout(panelVision);
   visionLayout->setContentsMargins(19, 18, 19, 18);
   visionLayout->setSpacing(14);

   QLabel *iconoVision = new QLabel("🚀");
   iconoVision->setStyleSheet(
       "font-size:31px; background:transparent; border:0;");
   iconoVision->setAlignment(Qt::AlignTop);

   QVBoxLayout *contenidoVision = new QVBoxLayout;
   contenidoVision->setSpacing(9);

   QLabel *tituloVision = new QLabel("Nuestra visión");
   tituloVision->setStyleSheet(
       "font-size:16px; font-weight:bold; color:#7256b5;"
       "background:transparent; border:0;");

   QLabel *textoVision = new QLabel(
       "Este proyecto es el comienzo de una idea que queremos "
       "hacer crecer.\n\n"
       "Nuestra meta es continuar desarrollándolo y convertirlo "
       "en una aplicación gratuita, accesible para estudiantes "
       "y cualquier persona interesada en aprender estadística.");
   textoVision->setWordWrap(true);
   textoVision->setStyleSheet(
       "font-size:12px; color:#52636a;"
       "background:transparent; border:0;");

   contenidoVision->addWidget(tituloVision);
   contenidoVision->addWidget(textoVision);
   contenidoVision->addStretch();

   visionLayout->addWidget(iconoVision);
   visionLayout->addLayout(contenidoVision, 1);

   bloquesInfo->addWidget(panelHerramienta, 1);
   bloquesInfo->addWidget(panelVision, 1);

   // MENSAJE INFERIOR
   QWidget *franjaFinal = new QWidget;
   franjaFinal->setStyleSheet(
       "background:#e2f3ef; border:1px solid #cce8e1;"
       "border-radius:12px;");

   QVBoxLayout *franjaLayout = new QVBoxLayout(franjaFinal);
   franjaLayout->setContentsMargins(20, 13, 20, 13);
   franjaLayout->setSpacing(5);

   QLabel *fraseFinal = new QLabel(
       "El conocimiento estadístico al alcance de todos.");
   fraseFinal->setStyleSheet(
       "color:#167f78; font-size:15px; font-weight:bold;"
       "background:transparent; border:0;");

   QLabel *textoFinal = new QLabel(
       "Una idea académica con la intención de convertirse "
       "en una herramienta abierta para la comunidad.");
   textoFinal->setWordWrap(true);
   textoFinal->setStyleSheet(
       "color:#526b69; font-size:12px;"
       "background:transparent; border:0;");

   franjaLayout->addWidget(fraseFinal);
   franjaLayout->addWidget(textoFinal);

   // NAVEGACION DEL BOTON
   auto cambiarVista = [vistas, botones](int indice) {
       vistas->setCurrentIndex(indice);
       for (int i = 0; i < botones.size(); i++)
           botones[i]->setChecked(i == indice);
   };

   QObject::connect(comenzar, &QPushButton::clicked,
                    [cambiarVista]() { cambiarVista(1); });

   QLabel *pieInicio = new QLabel(
       "STATLAB C++  |  Herramienta educativa de estadística");
   pieInicio->setStyleSheet(
       "color:#83949a; font-size:11px; background:transparent;");

   inicioLayout->addWidget(portada);
   inicioLayout->addLayout(bloquesInfo);
   inicioLayout->addWidget(franjaFinal);
   inicioLayout->addStretch();
   inicioLayout->addWidget(pieInicio);

// VISTA 2: MIS DATOS
    QWidget *datos = new QWidget;
    QVBoxLayout *datosLayout = new QVBoxLayout(datos);
    datosLayout->setContentsMargins(25, 25, 25, 25);
    datosLayout->setSpacing(12);

    QLabel *tituloDatos = new QLabel("Mis Datos");
    tituloDatos->setStyleSheet(
    "font-size:25px; font-weight:bold; color:white;"
    "background:qlineargradient(x1:0,y1:0,x2:1,y2:0,"
    "stop:0 #172b36,stop:1 #7256b5);"
    "padding:20px 24px; border-radius:13px;"
);
tituloDatos->setMinimumHeight(75);
tituloDatos->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
tituloDatos->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    QLabel *textoDatos = new QLabel(
        "Ingresa tus datos, crea variables o importa un archivo CSV.");
    textoDatos->setStyleSheet("color:#647783;");

    QTableWidget *tabla = new QTableWidget(5, 3);
    tabla->setHorizontalHeaderLabels(
        {"Variable 1", "Variable 2", "Variable 3"});
    tabla->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tabla->verticalHeader()->setDefaultSectionSize(38);
    tabla->setSelectionBehavior(QAbstractItemView::SelectItems);
    tabla->setSelectionMode(QAbstractItemView::ExtendedSelection);
    tabla->setAlternatingRowColors(true);

    QShortcut *atajoSuprimir =
        new QShortcut(QKeySequence(Qt::Key_Delete), tabla);

    QObject::connect(atajoSuprimir, &QShortcut::activated,
                     [tabla]() {
        const auto celdas = tabla->selectedItems();
        for (QTableWidgetItem *celda : celdas)
            celda->setText("");
    });
    tabla->setStyleSheet(
        "QTableWidget { background:white; color:#172b36;"
        "alternate-background-color:#edf5f4;"
        "gridline-color:#d7e5e4; border:1px solid #d7e5e4;"
        "font-size:13px; }"
        "QTableWidget::item { color:#172b36; padding:5px; }"
        "QTableWidget::item:selected { background:#c6e5df;"
        "color:#172b36; }"
        "QHeaderView::section { background:#e4f3f0;"
        "color:#172b36; padding:9px; font-weight:bold;"
        "border:1px solid #d7e5e4; }");

    QString estiloBoton =
        "QPushButton { background:#168d86; color:white;"
        "padding:9px 13px; border:0; border-radius:7px;"
        "font-weight:bold; }"
        "QPushButton:hover { background:#11736d; }";

    QString estiloSecundario =
        "QPushButton { background:#e5f2ef; color:#176b69;"
        "padding:9px 13px; border:1px solid #c8e1dc;"
        "border-radius:7px; font-weight:bold; }"
        "QPushButton:hover { background:#d9eeea; }";

    QPushButton *agregarFila = new QPushButton("+ Agregar registro");
    QPushButton *agregarColumna = new QPushButton("+ Agregar variable");
    QPushButton *eliminarFila = new QPushButton("Eliminar registro");
    QPushButton *eliminarColumna = new QPushButton("Eliminar variable");
    QPushButton *importarCSV = new QPushButton("Importar CSV");
    QPushButton *exportarCSV = new QPushButton("Exportar CSV");
    QPushButton *limpiarTabla = new QPushButton("Limpiar tabla");

    agregarFila->setStyleSheet(estiloBoton);
    agregarColumna->setStyleSheet(estiloBoton);
    eliminarFila->setStyleSheet(estiloSecundario);
    eliminarColumna->setStyleSheet(estiloSecundario);
    importarCSV->setStyleSheet(estiloSecundario);
    exportarCSV->setStyleSheet(estiloSecundario);
    limpiarTabla->setStyleSheet(
        "QPushButton { background:#fff0e9; color:#b94b2b;"
        "padding:9px 13px; border:1px solid #ffd1c2;"
        "border-radius:7px; font-weight:bold; }"
        "QPushButton:hover { background:#ffe0d5; }");

    bool confirmarAntesDeLimpiar = true;

    QObject::connect(limpiarTabla, &QPushButton::clicked,
                     [tabla, &confirmarAntesDeLimpiar]() {
        if (confirmarAntesDeLimpiar) {
            auto respuesta = QMessageBox::question(
                nullptr, "Limpiar tabla",
                "¿Deseas borrar todos los datos de la tabla?",
                QMessageBox::Yes | QMessageBox::No);

            if (respuesta != QMessageBox::Yes)
                return;
        }

        tabla->clearContents();
    });

    QLabel *resumenDatos = new QLabel;
    resumenDatos->setStyleSheet(
        "background:#e4f3f0; color:#176b69; padding:10px;"
        "border-radius:7px; font-weight:bold;");

    auto actualizarResumen = [tabla, resumenDatos]() {
        resumenDatos->setText(
            QString("Registros: %1     Variables: %2")
            .arg(tabla->rowCount())
            .arg(tabla->columnCount()));
    };

    QObject::connect(agregarFila, &QPushButton::clicked, [=]() {
        tabla->insertRow(tabla->rowCount());
        actualizarResumen();
    });

    QObject::connect(agregarColumna, &QPushButton::clicked,
                     [&ventana, tabla, actualizarResumen]() {
        bool ok;
        QString nombre = QInputDialog::getText(
            &ventana, "Nueva variable", "Nombre de la variable:",
            QLineEdit::Normal, "", &ok);

        if (ok && !nombre.trimmed().isEmpty()) {
            int columna = tabla->columnCount();
            tabla->insertColumn(columna);
            tabla->setHorizontalHeaderItem(
                columna, new QTableWidgetItem(nombre.trimmed()));
            actualizarResumen();
        }
    });

    QObject::connect(eliminarFila, &QPushButton::clicked,
                     [tabla, actualizarResumen]() {
        int fila = tabla->currentRow();

        if (fila < 0) {
            QMessageBox::information(nullptr, "Eliminar registro",
                "Primero selecciona una fila de la tabla.");
            return;
        }

        tabla->removeRow(fila);
        actualizarResumen();
    });

    QObject::connect(eliminarColumna, &QPushButton::clicked,
                     [tabla, actualizarResumen]() {
        int columna = tabla->currentColumn();

        if (columna < 0) {
            QMessageBox::information(nullptr, "Eliminar variable",
                "Primero selecciona una celda de la columna.");
            return;
        }

        tabla->removeColumn(columna);
        actualizarResumen();
    });

    QObject::connect(importarCSV, &QPushButton::clicked,
                     [&ventana, tabla, actualizarResumen]() {
        QString archivo = QFileDialog::getOpenFileName(
            &ventana, "Importar datos", "",
            "Archivos CSV (*.csv);;Todos los archivos (*)");

        if (archivo.isEmpty())
            return;

        QFile file(archivo);

        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QMessageBox::warning(nullptr, "Error",
                "No se pudo abrir el archivo.");
            return;
        }

        QTextStream entrada(&file);
        QStringList lineas;

        while (!entrada.atEnd())
            lineas.append(entrada.readLine());

        file.close();

        if (lineas.isEmpty()) {
            QMessageBox::warning(nullptr, "Archivo vacío",
                "El archivo no contiene datos.");
            return;
        }

        QStringList encabezados =
            lineas[0].split(',', Qt::KeepEmptyParts);

        tabla->clear();
        tabla->setRowCount(0);
        tabla->setColumnCount(encabezados.size());

        for (int c = 0; c < encabezados.size(); c++) {
            QString nombre = encabezados[c].trimmed();
            nombre.remove('"');
            tabla->setHorizontalHeaderItem(
                c, new QTableWidgetItem(nombre));
        }

        for (int i = 1; i < lineas.size(); i++) {
            QStringList valores =
                lineas[i].split(',', Qt::KeepEmptyParts);

            int fila = tabla->rowCount();
            tabla->insertRow(fila);

            for (int c = 0; c < encabezados.size(); c++) {
                QString valor = c < valores.size()
                    ? valores[c].trimmed() : "";
                valor.remove('"');
                tabla->setItem(fila, c,
                    new QTableWidgetItem(valor));
            }
        }

        actualizarResumen();

        QMessageBox::information(nullptr, "Importación completada",
            "Los datos se importaron a la tabla.");
    });


    QObject::connect(exportarCSV, &QPushButton::clicked,
                     [&ventana, tabla]() {
        QString archivo = QFileDialog::getSaveFileName(
            &ventana, "Exportar datos", "datos.csv",
            "Archivos CSV (*.csv)");

        if (archivo.isEmpty())
            return;

        if (!archivo.endsWith(".csv", Qt::CaseInsensitive))
            archivo += ".csv";

        QFile file(archivo);

        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QMessageBox::warning(nullptr, "Error",
                "No se pudo guardar el archivo.");
            return;
        }

        QTextStream salida(&file);

        auto escaparCSV = [](QString valor) {
            valor.replace("\"", "\"\"");

            if (valor.contains(',') || valor.contains('"') ||
                valor.contains('\n') || valor.contains('\r')) {
                valor = "\"" + valor + "\"";
            }

            return valor;
        };

        QStringList encabezados;

        for (int c = 0; c < tabla->columnCount(); c++) {
            auto item = tabla->horizontalHeaderItem(c);
            encabezados.append(
                escaparCSV(item ? item->text() : ""));
        }

        salida << encabezados.join(',') << '\n';

        for (int f = 0; f < tabla->rowCount(); f++) {
            QStringList valores;

            for (int c = 0; c < tabla->columnCount(); c++) {
                auto item = tabla->item(f, c);
                valores.append(
                    escaparCSV(item ? item->text() : ""));
            }

            salida << valores.join(',') << '\n';
        }

        file.close();

        QMessageBox::information(nullptr, "Exportación completada",
            "Los datos se guardaron correctamente en CSV.");
    });

    QHBoxLayout *accionesDatos = new QHBoxLayout;
    accionesDatos->addWidget(agregarFila);
    accionesDatos->addWidget(agregarColumna);
    accionesDatos->addWidget(eliminarFila);
    accionesDatos->addWidget(eliminarColumna);
    accionesDatos->addWidget(importarCSV);
accionesDatos->addWidget(exportarCSV);
    accionesDatos->addWidget(limpiarTabla);
    accionesDatos->addStretch();

    datosLayout->addWidget(tituloDatos);
    datosLayout->addWidget(textoDatos);
    datosLayout->addWidget(resumenDatos);
    datosLayout->addLayout(accionesDatos);
    datosLayout->addWidget(tabla);

    actualizarResumen();


   
    // VISTA 4: ANALIZAR TODO
    QWidget *analizar = new QWidget;
    QVBoxLayout *analizarLayout = new QVBoxLayout(analizar);
    analizarLayout->setContentsMargins(25, 25, 25, 25);
    analizarLayout->setSpacing(14);

    QLabel *tituloAnalizar = new QLabel("Analizar Todo");
    tituloAnalizar->setStyleSheet(
    "font-size:25px; font-weight:bold; color:white;"
    "background:qlineargradient(x1:0,y1:0,x2:1,y2:0,"
    "stop:0 #172b36,stop:1 #7256b5);"
    "padding:20px 24px; border-radius:13px;"
);
tituloAnalizar->setMinimumHeight(75);
tituloAnalizar->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
tituloAnalizar->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    QLabel *descripcionAnalizar = new QLabel(
        "Resultados estadísticos de todas tus variables numéricas.");
    descripcionAnalizar->setStyleSheet("color:#647783;");

    QLabel *estadoAnalisis = new QLabel(
        "Agrega datos en Mis Datos y presiona Actualizar análisis.");
    estadoAnalisis->setStyleSheet(
        "background:#e4f3f0; color:#176b69; padding:12px;"
        "border-radius:8px;");

    QPushButton *actualizarAnalisis =
        new QPushButton("Actualizar análisis");
    actualizarAnalisis->setStyleSheet(estiloBoton);

    QTableWidget *resultados = new QTableWidget;
    resultados->setColumnCount(8);
    resultados->setHorizontalHeaderLabels({
        "Variable", "Datos", "Media", "Mediana",
        "Moda", "Varianza", "Desv. estándar", "Q1 | Q2 | Q3"
    });
    resultados->horizontalHeader()->setSectionResizeMode(
        QHeaderView::ResizeToContents);
    resultados->setAlternatingRowColors(true);
    resultados->setStyleSheet(
        "QTableWidget { background:white; color:#172b36;"
        "alternate-background-color:#edf5f4;"
        "gridline-color:#d7e5e4; border:1px solid #d7e5e4;"
        "font-size:12px; }"
        "QTableWidget::item { color:#172b36; padding:5px; }"
        "QTableWidget::item:selected { background:#c6e5df;"
        "color:#172b36; }"
        "QHeaderView::section { background:#e4f3f0;"
        "color:#172b36; padding:8px; font-weight:bold; }");

    int decimalesResultados = 4;

    auto calcularAnalisis = [tabla, resultados, estadoAnalisis, &decimalesResultados]() {
        resultados->setRowCount(0);
        int variablesAnalizadas = 0;

        for (int c = 0; c < tabla->columnCount(); c++) {
            QVector<double> valores;

            for (int f = 0; f < tabla->rowCount(); f++) {
                QTableWidgetItem *celda = tabla->item(f, c);

                if (!celda || celda->text().trimmed().isEmpty())
                    continue;

                bool valido = false;
                double numero = celda->text().trimmed().toDouble(&valido);

                if (valido && std::isfinite(numero))
                    valores.append(numero);
            }

            if (valores.isEmpty())
                continue;

            std::sort(valores.begin(), valores.end());

            int n = valores.size();
            double suma = 0;

            for (double x : valores)
                suma += x;

            double media = suma / n;

            double mediana;
            if (n % 2 == 0)
                mediana = (valores[n / 2 - 1] + valores[n / 2]) / 2.0;
            else
                mediana = valores[n / 2];

            double varianza = 0;
            for (double x : valores)
                varianza += (x - media) * (x - media);

            // Varianza muestral
            varianza /= (n - 1);

            double desviacion = std::sqrt(varianza);

            // Moda: puede haber más de una
            QString moda = "Sin moda";
            int frecuenciaMaxima = 1;
            QStringList modas;

            for (int i = 0; i < n; ) {
                int j = i + 1;

                while (j < n && valores[j] == valores[i])
                    j++;

                int frecuencia = j - i;

                if (frecuencia > frecuenciaMaxima) {
                    frecuenciaMaxima = frecuencia;
                    modas.clear();
                    modas.append(QString::number(valores[i], 'f', decimalesResultados));
                } else if (frecuencia == frecuenciaMaxima &&
                           frecuencia > 1) {
                    modas.append(QString::number(valores[i], 'f', decimalesResultados));
                }

                i = j;
            }

            if (!modas.isEmpty())
                moda = modas.join(", ");

            // Cuartiles por mediana de las mitades
            auto medianaRango = [](const QVector<double> &v,
                                   int inicio, int fin) {
                int cantidad = fin - inicio;

                if (cantidad <= 0)
                    return 0.0;

                if (cantidad % 2 == 0)
                    return (v[inicio + cantidad / 2 - 1] +
                            v[inicio + cantidad / 2]) / 2.0;

                return v[inicio + cantidad / 2];
            };

            double q2 = mediana;
            double q1 = medianaRango(valores, 0, n / 2);
            double q3 = medianaRango(
                valores, (n + 1) / 2, n);

            int fila = resultados->rowCount();
            resultados->insertRow(fila);

            QString nombre = tabla->horizontalHeaderItem(c)
                ? tabla->horizontalHeaderItem(c)->text()
                : QString("Variable %1").arg(c + 1);

            QStringList datosCuartiles;
            datosCuartiles
                << QString::number(q1, 'f', decimalesResultados)
                << QString::number(q2, 'f', decimalesResultados)
                << QString::number(q3, 'f', decimalesResultados);

            QStringList celdas = {
                nombre,
                QString::number(n),
                QString::number(media, 'f', decimalesResultados),
                QString::number(mediana, 'f', decimalesResultados),
                moda,
                QString::number(varianza, 'f', decimalesResultados),
                QString::number(desviacion, 'f', decimalesResultados),
                datosCuartiles.join(" | ")
            };

            for (int k = 0; k < celdas.size(); k++) {
                resultados->setItem(
                    fila, k, new QTableWidgetItem(celdas[k]));
            }

            variablesAnalizadas++;
        }

        if (variablesAnalizadas == 0) {
            estadoAnalisis->setText(
                "No hay datos numéricos para analizar. "
                "Agrega números en Mis Datos.");
        } else {
            estadoAnalisis->setText(
                QString("Análisis completado: %1 variable(s) numérica(s). "
                        "Varianza calculada como muestra.")
                .arg(variablesAnalizadas));
        }
    };

    QObject::connect(actualizarAnalisis,
                     &QPushButton::clicked, calcularAnalisis);

    analizarLayout->addWidget(tituloAnalizar);
    analizarLayout->addWidget(descripcionAnalizar);
    analizarLayout->addWidget(estadoAnalisis);
    analizarLayout->addWidget(actualizarAnalisis);
    analizarLayout->addWidget(resultados);
    analizarLayout->addStretch();
  // ===== ANÁLISIS INDIVIDUAL =====
QWidget *individual = new QWidget;
individual->setStyleSheet("background:#f3f6fb;");

QVBoxLayout *individualLayout = new QVBoxLayout(individual);
individualLayout->setContentsMargins(30, 26, 30, 26);
individualLayout->setSpacing(17);

QLabel *individualTitle = new QLabel("Análisis Individual");
individualTitle->setStyleSheet(
    "font-size:25px; font-weight:bold; color:white;"
    "background:qlineargradient(x1:0,y1:0,x2:1,y2:0,"
    "stop:0 #172b36,stop:1 #7256b5);"
    "padding:20px 24px; border-radius:13px;"
);
individualTitle->setMinimumHeight(75);
individualTitle->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
individualTitle->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

QLabel *individualDescription = new QLabel(
    "Explora tus datos y consulta los resultados de cada concepto estadístico.");
individualDescription->setWordWrap(true);
individualDescription->setStyleSheet(
    "font-size:14px; color:#71828d;");

QComboBox *variableCombo = new QComboBox;
QComboBox *conceptoCombo = new QComboBox;

conceptoCombo->addItems({
    "Media", "Mediana", "Moda",
    "Varianza", "Desviación estándar",
    "Cuartiles y percentiles", "Covarianza"
});

for (int c = 0; c < tabla->columnCount(); ++c) {
    QString nombre = tabla->horizontalHeaderItem(c)
        ? tabla->horizontalHeaderItem(c)->text()
        : QString("Variable %1").arg(c + 1);

    if (nombre.trimmed().isEmpty())
        nombre = QString("Variable %1").arg(c + 1);

    variableCombo->addItem(nombre, c);
}

QString estiloSelector =
    "QComboBox { background:white; color:#263d49;"
    "border:1px solid #d5e1e8; border-radius:8px;"
    "padding:10px; font-size:14px; min-height:22px; }"
    "QComboBox:hover { border:1px solid #14a99b; }"
    "QComboBox QAbstractItemView { background:white;"
    "color:#263d49; selection-background-color:#d9f2ee; }";

QComboBox *segundaVariableCombo = new QComboBox;

for (int c = 0; c < tabla->columnCount(); ++c) {
    QString nombre = tabla->horizontalHeaderItem(c)
        ? tabla->horizontalHeaderItem(c)->text()
        : QString("Variable %1").arg(c + 1);

    if (nombre.trimmed().isEmpty())
        nombre = QString("Variable %1").arg(c + 1);

    segundaVariableCombo->addItem(nombre, c);
}

variableCombo->setStyleSheet(estiloSelector);
segundaVariableCombo->setStyleSheet(estiloSelector);
conceptoCombo->setStyleSheet(estiloSelector);

QWidget *selectoresPanel = new QWidget(individual);
selectoresPanel->setStyleSheet(
    "background:white; border:1px solid #dce6ed; border-radius:13px;");

QHBoxLayout *individualSelectors = new QHBoxLayout(selectoresPanel);
individualSelectors->setContentsMargins(18, 15, 18, 15);
individualSelectors->setSpacing(18);

QVBoxLayout *variableLayout = new QVBoxLayout;
QLabel *etiquetaVariable = new QLabel("VARIABLE");
etiquetaVariable->setStyleSheet(
    "color:#607783; font-size:11px; font-weight:bold; border:none;");
variableLayout->addWidget(etiquetaVariable);
variableLayout->addWidget(variableCombo);

QVBoxLayout *conceptoLayout = new QVBoxLayout;
QLabel *etiquetaConcepto = new QLabel("CONCEPTO ESTADÍSTICO");
etiquetaConcepto->setStyleSheet(
    "color:#607783; font-size:11px; font-weight:bold; border:none;");
conceptoLayout->addWidget(etiquetaConcepto);
conceptoLayout->addWidget(conceptoCombo);

individualSelectors->addLayout(variableLayout, 1);

QWidget *segundaVariablePanel = new QWidget(selectoresPanel);
QVBoxLayout *segundaVariableLayout =
    new QVBoxLayout(segundaVariablePanel);
segundaVariableLayout->setContentsMargins(0, 0, 0, 0);

QLabel *etiquetaSegundaVariable = new QLabel("SEGUNDA VARIABLE");
etiquetaSegundaVariable->setStyleSheet(
    "color:#607783; font-size:11px; font-weight:bold; border:none;");
segundaVariableLayout->addWidget(etiquetaSegundaVariable);
segundaVariableLayout->addWidget(segundaVariableCombo);

individualSelectors->addWidget(segundaVariablePanel, 1);
segundaVariablePanel->hide();

individualSelectors->addLayout(conceptoLayout, 1);

QObject::connect(conceptoCombo, &QComboBox::currentTextChanged,
    segundaVariablePanel, [segundaVariablePanel](const QString &texto) {
        segundaVariablePanel->setVisible(texto == "Covarianza");
    });

QPushButton *calcularIndividual =
    new QPushButton("Calcular concepto");
calcularIndividual->setCursor(Qt::PointingHandCursor);
calcularIndividual->setMinimumHeight(43);
calcularIndividual->setStyleSheet(
    "QPushButton { background:#119b91; color:white;"
    "border:none; border-radius:9px; padding:10px 20px;"
    "font-size:14px; font-weight:bold; }"
    "QPushButton:hover { background:#087f78; }"
    "QPushButton:pressed { background:#066a65; }");

QLabel *resultadoIndividual =
    new QLabel("Aquí aparecerá el resultado.");
resultadoIndividual->setWordWrap(true);
resultadoIndividual->setMinimumHeight(65);
resultadoIndividual->setContentsMargins(18, 12, 18, 12);
resultadoIndividual->setStyleSheet(
    "background:white; color:#087f78; font-size:20px;"
    "font-weight:bold; border:1px solid #dce6ed;"
    "border-left:5px solid #14a99b; border-radius:12px;");

QLabel *procedimientoIndividual =
    new QLabel("El procedimiento aparecerá después del cálculo.");
procedimientoIndividual->setWordWrap(true);
procedimientoIndividual->setMinimumHeight(95);
procedimientoIndividual->setContentsMargins(18, 14, 18, 14);
procedimientoIndividual->setStyleSheet(
    "background:white; color:#405563; font-size:14px;"
    "border:1px solid #dce6ed; border-radius:12px;");

QTextEdit *codigoIndividual = new QTextEdit(individual);
codigoIndividual->setReadOnly(true);
codigoIndividual->setPlainText(
    "Selecciona un concepto y presiona Calcular concepto.");
codigoIndividual->hide();

QPushButton *verCodigoIndividual =
    new QPushButton("Ver código fuente  </>");
verCodigoIndividual->setCursor(Qt::PointingHandCursor);
verCodigoIndividual->setMinimumHeight(40);
verCodigoIndividual->setStyleSheet(
    "QPushButton { background:#e9eff8; color:#315477;"
    "border:1px solid #d2deeb; border-radius:9px;"
    "padding:9px 18px; font-size:13px; font-weight:bold; }"
    "QPushButton:hover { background:#dce8f5; border-color:#9db7d0; }");

individualLayout->addWidget(individualTitle);
individualLayout->addWidget(individualDescription);
individualLayout->addWidget(selectoresPanel);
individualLayout->addWidget(calcularIndividual);
individualLayout->addWidget(resultadoIndividual);
individualLayout->addWidget(procedimientoIndividual);
individualLayout->addWidget(verCodigoIndividual);
individualLayout->addStretch();

QObject::connect(verCodigoIndividual, &QPushButton::clicked,
    [individual, codigoIndividual]() {
        QDialog dialog(individual);
        dialog.setWindowTitle("Código fuente C++");
        dialog.resize(760, 520);
        dialog.setModal(true);

        QVBoxLayout *dialogLayout = new QVBoxLayout(&dialog);

        QTextEdit *visorCodigo = new QTextEdit(&dialog);
        visorCodigo->setReadOnly(true);
        visorCodigo->setPlainText(codigoIndividual->toPlainText());
        visorCodigo->setStyleSheet(
            "QTextEdit { background:#17243b; color:#e5f2ef;"
            "border:1px solid #33476b; border-radius:9px;"
            "padding:12px; font-family:monospace; font-size:12px; }");

        QPushButton *cerrarCodigo = new QPushButton("Cerrar");
        dialogLayout->addWidget(visorCodigo);
        dialogLayout->addWidget(cerrarCodigo);

        QObject::connect(cerrarCodigo, &QPushButton::clicked,
                         &dialog, &QDialog::accept);

        dialog.exec();
    });

QObject::connect(calcularIndividual, &QPushButton::clicked,
    [tabla, variableCombo, segundaVariableCombo, conceptoCombo,
     resultadoIndividual, procedimientoIndividual,
     codigoIndividual, &decimalesResultados]() {

    int columna = variableCombo->currentData().toInt();
    QVector<double> datos;

    for (int fila = 0; fila < tabla->rowCount(); ++fila) {
        QTableWidgetItem *item = tabla->item(fila, columna);

        if (item) {
            bool valido;
            double valor = item->text().toDouble(&valido);

            if (valido)
                datos.append(valor);
        }
    }

    if (datos.isEmpty()) {
        resultadoIndividual->setText(
            "No hay datos numéricos en esta variable.");
        procedimientoIndividual->setText(
            "Agrega datos numéricos en el apartado Mis Datos.");
        return;
    }

    std::sort(datos.begin(), datos.end());

    int n = datos.size();
    double suma = 0;

    for (double valor : datos)
        suma += valor;

    auto obtenerMediana = [](QVector<double> valores) {
        std::sort(valores.begin(), valores.end());
        int cantidad = valores.size();

        if (cantidad == 0)
            return 0.0;

        if (cantidad % 2 == 1)
            return valores[cantidad / 2];

        return (valores[cantidad / 2 - 1] +
                valores[cantidad / 2]) / 2.0;
    };

    QString concepto = conceptoCombo->currentText();
    QString resultado;
    QString procedimiento;

    if (concepto == "Covarianza") {
        int columnaY = segundaVariableCombo->currentData().toInt();

        if (columna == columnaY) {
            resultado = "Selecciona dos variables diferentes.";
            procedimiento =
                "La covarianza compara dos variables numéricas distintas.";
        } else {
            QVector<double> valoresX;
            QVector<double> valoresY;

            for (int fila = 0; fila < tabla->rowCount(); ++fila) {
                QTableWidgetItem *itemX = tabla->item(fila, columna);
                QTableWidgetItem *itemY = tabla->item(fila, columnaY);

                if (itemX && itemY) {
                    bool validoX = false;
                    bool validoY = false;

                    double x = itemX->text().toDouble(&validoX);
                    double y = itemY->text().toDouble(&validoY);

                    if (validoX && validoY) {
                        valoresX.append(x);
                        valoresY.append(y);
                    }
                }
            }

            int cantidad = valoresX.size();

            if (cantidad < 2) {
                resultado = "Se necesitan al menos dos pares válidos.";
                procedimiento =
                    "Verifica que ambas variables tengan valores numéricos "
                    "en al menos dos filas coincidentes.";
            } else {
                double mediaX = 0;
                double mediaY = 0;

                for (int i = 0; i < cantidad; ++i) {
                    mediaX += valoresX[i];
                    mediaY += valoresY[i];
                }

                mediaX /= cantidad;
                mediaY /= cantidad;

                double sumaProductos = 0;

                for (int i = 0; i < cantidad; ++i) {
                    sumaProductos +=
                        (valoresX[i] - mediaX) *
                        (valoresY[i] - mediaY);
                }

                double covarianza = sumaProductos / (cantidad - 1);

                resultado = "Covarianza muestral: " +
                    QString::number(covarianza, 'f', decimalesResultados);

                procedimiento =
                    "Se utilizan únicamente las filas que contienen "
                    "un valor numérico válido en ambas variables.\n\n"
                    "Pares válidos = " + QString::number(cantidad) +
                    "\nMedia de X = " +
                    QString::number(mediaX, 'f', decimalesResultados) +
                    "\nMedia de Y = " +
                    QString::number(mediaY, 'f', decimalesResultados) +
                    "\nSuma de productos = " +
                    QString::number(sumaProductos, 'f', decimalesResultados) +
                    "\nCovarianza = suma de productos / (n - 1).";
            }
        }
    }
    else if (concepto == "Media") {
        double media = suma / n;

        resultado = "Media: " + QString::number(media, 'f', decimalesResultados);
        procedimiento =
            "Se suman todos los valores y se dividen entre la cantidad "
            "de datos.\n\n"
            "Suma = " + QString::number(suma, 'f', decimalesResultados) +
            "\nCantidad de datos = " + QString::number(n) +
            "\nMedia = " + QString::number(suma, 'f', decimalesResultados) +
            " / " + QString::number(n);
    }
    else if (concepto == "Mediana") {
        double mediana = obtenerMediana(datos);

        resultado = "Mediana: " +
                    QString::number(mediana, 'f', decimalesResultados);
        procedimiento =
            "Se ordenan los datos de menor a mayor. "
            "Como hay " + QString::number(n) +
            " datos, se obtiene el valor central o el promedio "
            "de los dos valores centrales.";
    }
    else if (concepto == "Moda") {
        int frecuenciaMaxima = 0;
        QVector<double> modas;

        for (int i = 0; i < n; ) {
            int frecuencia = 1;
            int j = i + 1;

            while (j < n && datos[j] == datos[i]) {
                frecuencia++;
                j++;
            }

            if (frecuencia > frecuenciaMaxima) {
                frecuenciaMaxima = frecuencia;
                modas.clear();
                modas.append(datos[i]);
            } else if (frecuencia == frecuenciaMaxima) {
                modas.append(datos[i]);
            }

            i = j;
        }

        if (frecuenciaMaxima == 1) {
            resultado = "No hay moda";
            procedimiento =
                "Ningún valor se repite. Todos aparecen una sola vez.";
        } else {
            QStringList listaModas;

            for (double valor : modas)
                listaModas.append(QString::number(valor, 'f', decimalesResultados));

            resultado = "Moda(s): " + listaModas.join(", ");
            procedimiento =
                "Los valores que más se repiten son: " +
                listaModas.join(", ") +
                ". Cada uno aparece " +
                QString::number(frecuenciaMaxima) + " veces.";
        }
    }
    else if (concepto == "Varianza" ||
             concepto == "Desviación estándar") {

        if (n < 2) {
            resultadoIndividual->setText(
                "Se necesitan al menos dos datos.");
            procedimientoIndividual->setText(
                "La varianza muestral y la desviación estándar "
                "requieren un mínimo de dos valores.");
            return;
        }

        double media = suma / n;
        double sumaCuadrados = 0;

        for (double valor : datos)
            sumaCuadrados += (valor - media) * (valor - media);

        double varianza = sumaCuadrados / (n - 1);
        double desviacion = std::sqrt(varianza);

        if (concepto == "Varianza") {
            resultado = "Varianza muestral: " +
                        QString::number(varianza, 'f', decimalesResultados);
        } else {
            resultado = "Desviación estándar muestral: " +
                        QString::number(desviacion, 'f', decimalesResultados);
        }

        procedimiento =
            "Primero se calcula la media: " +
            QString::number(media, 'f', decimalesResultados) +
            ". Después se suman los cuadrados de las diferencias "
            "entre cada dato y la media.\n\n"
            "Suma de cuadrados = " +
            QString::number(sumaCuadrados, 'f', decimalesResultados) +
            "\nVarianza muestral = suma de cuadrados / " +
            QString::number(n - 1) +
            "\nDesviación estándar = raíz cuadrada de la varianza.";
    }
    else if (concepto == "Cuartiles y percentiles") {
        QVector<double> mitadInferior;
        QVector<double> mitadSuperior;

        int centro = n / 2;

        for (int i = 0; i < centro; ++i)
            mitadInferior.append(datos[i]);

        int inicioSuperior = (n % 2 == 0) ? centro : centro + 1;

        for (int i = inicioSuperior; i < n; ++i)
            mitadSuperior.append(datos[i]);

        double q1 = obtenerMediana(mitadInferior);
        double q2 = obtenerMediana(datos);
        double q3 = obtenerMediana(mitadSuperior);

        resultado =
            "Q1: " + QString::number(q1, 'f', decimalesResultados) +
            "     Q2: " + QString::number(q2, 'f', decimalesResultados) +
            "     Q3: " + QString::number(q3, 'f', decimalesResultados);

        procedimiento =
            "Los cuartiles dividen los datos ordenados en cuatro partes.\n\n"
            "Q1 representa el 25 %, Q2 el 50 % (mediana) "
            "y Q3 el 75 %.\n\n"
            "Se utilizó la mediana de las mitades de los datos.";
    }

    QString codigo;

    if (concepto == "Covarianza") {
        codigo = R"CPP(double mediaX = 0, mediaY = 0;
int n = valoresX.size();

for (int i = 0; i < n; ++i) {
    mediaX += valoresX[i];
    mediaY += valoresY[i];
}

mediaX /= n;
mediaY /= n;

double sumaProductos = 0;

for (int i = 0; i < n; ++i) {
    sumaProductos +=
        (valoresX[i] - mediaX) * (valoresY[i] - mediaY);
}

double covarianza = sumaProductos / (n - 1);)CPP";
    }
    else if (concepto == "Media") {
        codigo = R"CPP(double suma = 0;

for (double valor : datos)
    suma += valor;

double media = suma / datos.size();)CPP";
    }
    else if (concepto == "Mediana") {
        codigo = R"CPP(std::sort(datos.begin(), datos.end());

int n = datos.size();

if (n % 2 == 1)
    mediana = datos[n / 2];
else
    mediana = (datos[n / 2 - 1] +
               datos[n / 2]) / 2.0;)CPP";
    }
    else if (concepto == "Moda") {
        codigo = R"CPP(int frecuenciaMaxima = 0;
QVector<double> modas;

for (int i = 0; i < n; ) {
    int frecuencia = 1;
    int j = i + 1;

    while (j < n && datos[j] == datos[i]) {
        frecuencia++;
        j++;
    }

    if (frecuencia > frecuenciaMaxima) {
        frecuenciaMaxima = frecuencia;
        modas.clear();
        modas.append(datos[i]);
    } else if (frecuencia == frecuenciaMaxima) {
        modas.append(datos[i]);
    }

    i = j;
})CPP";
    }
    else if (concepto == "Varianza") {
        codigo = R"CPP(double media = suma / n;
double sumaCuadrados = 0;

for (double valor : datos)
    sumaCuadrados += (valor - media) *
                     (valor - media);

double varianza = sumaCuadrados / (n - 1);)CPP";
    }
    else if (concepto == "Desviación estándar") {
        codigo = R"CPP(double media = suma / n;
double sumaCuadrados = 0;

for (double valor : datos)
    sumaCuadrados += (valor - media) *
                     (valor - media);

double varianza = sumaCuadrados / (n - 1);
double desviacion = std::sqrt(varianza);)CPP";
    }
    else if (concepto == "Cuartiles y percentiles") {
        codigo = R"CPP(int centro = n / 2;

for (int i = 0; i < centro; ++i)
    mitadInferior.append(datos[i]);

int inicioSuperior =
    (n % 2 == 0) ? centro : centro + 1;

for (int i = inicioSuperior; i < n; ++i)
    mitadSuperior.append(datos[i]);

double q1 = obtenerMediana(mitadInferior);
double q2 = obtenerMediana(datos);
double q3 = obtenerMediana(mitadSuperior);)CPP";
    }

    codigoIndividual->setPlainText(codigo);
    resultadoIndividual->setText(resultado);
    procedimientoIndividual->setText(procedimiento);
});
// ===== FIN DE ANÁLISIS INDIVIDUAL =====


    // ===== APARTADO INTERACTIVO: 14 CONCEPTOS =====
    QWidget *conceptos = new QWidget;
    QVBoxLayout *conceptosLayout = new QVBoxLayout(conceptos);
    conceptosLayout->setContentsMargins(30, 25, 30, 25);
    conceptosLayout->setSpacing(16);

    QLabel *tituloConceptos = new QLabel("Conceptos de Estadística Descriptiva");
    tituloConceptos->setStyleSheet(
        "font-size:25px; font-weight:bold; color:white;"
        "background:qlineargradient(x1:0,y1:0,x2:1,y2:0,"
        "stop:0 #172b36,stop:1 #7256b5);"
        "padding:22px; border-radius:13px;");

    QLabel *descripcionConceptos = new QLabel(
        "Selecciona un concepto para consultar su definición, fórmula y ejemplo.");
    descripcionConceptos->setWordWrap(true);
    descripcionConceptos->setStyleSheet(
        "font-size:14px; color:#52627b; padding:5px 2px;");

    QListWidget *selectorConceptos = new QListWidget;

    QStringList nombresConceptos = {
        "01   Media",
        "02   Mediana",
        "03   Moda",
        "04   Histograma",
        "05   Matriz de correlación",
        "06   Varianza",
        "07   Desviación estándar",
        "08   Caja y bigotes",
        "09   Percentiles",
        "10   Ajuste de curvas",
        "11   Gráficos XY",
        "12   Clusters",
        "13   Correlación",
        "14   Covarianza"
    };

    selectorConceptos->addItems(nombresConceptos);
    selectorConceptos->setMinimumWidth(165);
selectorConceptos->setMaximumWidth(245);
selectorConceptos->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
selectorConceptos->setSpacing(5);
    selectorConceptos->setCurrentRow(0);
    selectorConceptos->setStyleSheet(
        "QListWidget { background:#e4f3f0; color:#176b69;"
        "border:1px solid #d5def0; border-radius:12px;"
        "padding:9px; font-size:14px; outline:0; }"
        "QListWidget::item { padding:13px 9px; margin:2px;"
        "border-radius:8px; }"
        "QListWidget::item:hover { background:#d9eeea; }"
        "QListWidget::item:selected { background:#7256b5;"
        "color:white; font-weight:bold; }");

    QStringList explicaciones = {
        QString::fromUtf8(R"HTML(
<h2>1. Media aritmética</h2>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Definición:</span> Es la medida de tendencia central que representa el promedio de los datos.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Fórmula:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">x̄ = Σxᵢ / n</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Símbolos:</span> x̄ = media, xᵢ = cada observación, n = número total de datos y Σ = suma.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Procedimiento:</span> Sumar todos los valores y dividir el resultado entre la cantidad de observaciones.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Ejemplo:</span> Datos: 4, 6 y 8. Media = (4 + 6 + 8) / 3 = 6.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Interpretación:</span> El promedio de los datos es 6. Puede verse afectado por valores extremos.</p>
)HTML"),
        QString::fromUtf8(R"HTML(
<h2>2. Mediana</h2>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Definición:</span> Es el valor central de los datos cuando están ordenados de menor a mayor.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Fórmula:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">Si n es impar, se toma la posición (n + 1) / 2. Si n es par, se promedian los valores de las posiciones n / 2 y (n / 2) + 1.</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Símbolos:</span> n = cantidad de observaciones.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Procedimiento:</span> Ordenar los datos y localizar el valor central. Si hay una cantidad par, calcular el promedio de los dos valores centrales.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Ejemplo:</span> 2, 5, 7 tiene mediana 5. En 2, 4, 6, 8 la mediana es (4 + 6) / 2 = 5.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Interpretación:</span> Divide el conjunto ordenado en dos partes con aproximadamente la misma cantidad de observaciones.</p>
)HTML"),
        QString::fromUtf8(R"HTML(
<h2>3. Moda</h2>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Definición:</span> Es el valor que aparece con mayor frecuencia dentro del conjunto de datos.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Expresión:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">Moda = valor cuya frecuencia es máxima.</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Símbolos:</span> f(x) representa la cantidad de veces que aparece el valor x.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Procedimiento:</span> Contar las repeticiones de cada valor e identificar el que tenga mayor frecuencia.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Ejemplo:</span> En 2, 3, 3, 5, 7, la moda es 3 porque aparece dos veces.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Interpretación:</span> Puede existir una moda, varias modas o ningún valor que destaque por su frecuencia.</p>
)HTML"),
        QString::fromUtf8(R"HTML(
<h2>4. Histograma</h2>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Definición:</span> Es una gráfica de barras contiguas que representa la distribución de una variable numérica agrupada en intervalos.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Frecuencia absoluta:</span> fⱼ = cantidad de datos que pertenecen al intervalo j.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Frecuencia relativa:</span> hⱼ = fⱼ / n.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Símbolos:</span> fⱼ = frecuencia del intervalo, hⱼ = frecuencia relativa y n = total de observaciones.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Procedimiento:</span> Identificar el valor mínimo y máximo, establecer intervalos, contar los datos de cada intervalo y representar las frecuencias mediante barras.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Ejemplo:</span> Si un intervalo contiene 5 observaciones de un total de 20, su frecuencia relativa es 5 / 20 = 0.25, equivalente al 25 %.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Interpretación:</span> Permite observar la concentración, dispersión, forma y posibles valores extremos de los datos.</p>
)HTML"),
        QString::fromUtf8(R"HTML(
<h2>5. Matriz de correlación</h2>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Definición:</span> Es una tabla cuadrada que reúne los coeficientes de correlación entre diferentes variables numéricas.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Representación:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">R = [rᵢⱼ], donde cada elemento representa la correlación entre las variables i y j.</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Propiedades:</span> La diagonal principal contiene valores iguales a 1; la matriz es simétrica y sus coeficientes se encuentran entre -1 y 1.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Procedimiento:</span> Calcular la correlación de cada pareja de variables y colocar los resultados en las posiciones correspondientes de la matriz.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Ejemplo:</span> Se pueden comparar horas de estudio, asistencia y calificaciones. Un coeficiente de 0.90 indica una relación lineal positiva fuerte.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Interpretación:</span> Los valores positivos indican asociación directa, los negativos asociación inversa y los cercanos a cero poca asociación lineal.</p>
)HTML"),
        QString::fromUtf8(R"HTML(
<h2>6. Varianza</h2>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Definición:</span> Mide la dispersión de los datos respecto a su media mediante las diferencias elevadas al cuadrado.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Fórmula muestral:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">s² = Σ(xᵢ - x̄)² / (n - 1).</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Símbolos:</span> s² = varianza muestral, xᵢ = cada dato, x̄ = media y n = tamaño de la muestra.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Procedimiento:</span> Calcular la media, restarla a cada observación, elevar cada diferencia al cuadrado, sumar los resultados y dividir entre n - 1.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Ejemplo:</span> Para 2, 4 y 6, la media es 4. La varianza muestral es [(2-4)² + (4-4)² + (6-4)²] / 2 = 4.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Interpretación:</span> Una varianza mayor representa mayor dispersión. Se expresa en unidades al cuadrado.</p>
)HTML"),
        QString::fromUtf8(R"HTML(
<h2>7. Desviación estándar</h2>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Definición:</span> Mide qué tan separados están los datos respecto a la media. Es la raíz cuadrada de la varianza.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Fórmula muestral:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">s = √[Σ(xᵢ - x̄)² / (n - 1)].</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Símbolos:</span> s = desviación estándar, xᵢ = cada dato, x̄ = media y n = tamaño de la muestra.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Procedimiento:</span> Calcular la varianza muestral y obtener su raíz cuadrada.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Ejemplo:</span> Si la varianza es 25, la desviación estándar es √25 = 5.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Interpretación:</span> Cuanto mayor sea la desviación estándar, mayor suele ser la separación de los datos respecto al promedio. Se expresa en las mismas unidades que los datos.</p>
)HTML"),
        QString::fromUtf8(R"HTML(
<h2>8. Caja y bigotes</h2>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Definición:</span> Es una representación gráfica que resume la distribución de los datos mediante cuartiles y valores extremos.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Elementos:</span> Q1 representa el primer cuartil, Q2 la mediana y Q3 el tercer cuartil.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Rango intercuartílico:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">RIC = Q3 - Q1.</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Límites para valores atípicos:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">Límite inferior = Q1 - 1.5(RIC). Límite superior = Q3 + 1.5(RIC).</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Procedimiento:</span> Ordenar los datos, calcular los cuartiles, construir la caja entre Q1 y Q3 y marcar la mediana. Los límites permiten identificar posibles valores atípicos.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Ejemplo:</span> Si Q1 = 10 y Q3 = 20, entonces RIC = 10 y la caja se extiende de 10 a 20.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Interpretación:</span> Facilita la comparación de la posición central, dispersión y posibles valores extremos.</p>
)HTML"),
        QString::fromUtf8(R"HTML(
<h2>9. Percentiles, cuartiles y deciles</h2>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Definición:</span> Son medidas de posición que dividen los datos ordenados en partes iguales.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Clasificación:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">Los percentiles dividen en 100 partes, los cuartiles en 4 y los deciles en 10.</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Relaciones:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">Q1 = P25, Q2 = P50, Q3 = P75 y D5 = P50.</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Procedimiento:</span> Ordenar los datos, determinar la posición correspondiente al porcentaje solicitado y localizar el valor. La interpolación puede variar según el método estadístico utilizado.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Ejemplo:</span> El percentil 75 indica el valor por debajo del cual se encuentra aproximadamente el 75 % de las observaciones.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Interpretación:</span> Permiten conocer la posición relativa de una observación dentro de una distribución.</p>
)HTML"),
        QString::fromUtf8(R"HTML(
<h2>10. Ajuste de curvas</h2>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Definición:</span> Consiste en encontrar una función matemática que represente la tendencia de un conjunto de datos.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Modelo lineal:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">ŷ = a + bx.</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Pendiente:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">b = Σ[(xᵢ - x̄)(yᵢ - ȳ)] / Σ(xᵢ - x̄)².</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Intercepto:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">a = ȳ - bx̄.</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Símbolos:</span> x̄ y ȳ son las medias de X y Y; a es el intercepto, b la pendiente y ŷ el valor estimado.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Procedimiento:</span> Calcular las medias, obtener la pendiente, calcular el intercepto y construir la recta que mejor representa la tendencia lineal mediante mínimos cuadrados.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Ejemplo:</span> Si ŷ = 2 + 3x, para x = 4 se estima y = 14.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Interpretación:</span> La pendiente indica cuánto cambia el valor estimado de Y por cada unidad que aumenta X. El ajuste no demuestra causalidad.</p>
)HTML"),
        QString::fromUtf8(R"HTML(
<h2>11. Gráficos XY</h2>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Definición:</span> Son diagramas de dispersión que muestran la relación entre dos variables numéricas.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Representación:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">Cada observación se representa mediante el punto (xᵢ, yᵢ).</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Símbolos:</span> xᵢ corresponde al valor de la variable del eje horizontal y yᵢ al valor de la variable del eje vertical.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Procedimiento:</span> Seleccionar dos variables, asociar cada par de valores y representar los puntos en el plano cartesiano.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Ejemplo:</span> Representar las horas de estudio en X y las calificaciones en Y.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Interpretación:</span> Una tendencia ascendente indica asociación positiva; una descendente, asociación negativa. Los puntos dispersos pueden indicar una relación lineal débil.</p>
)HTML"),
        QString::fromUtf8(R"HTML(
<h2>12. Análisis de clusters</h2>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Definición:</span> Es una técnica que agrupa observaciones con características similares y separa aquellas que presentan diferencias.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Método K-means:</span> Cada observación se asigna al centroide más cercano.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Distancia euclidiana:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">d(x, μ) = √Σ(xⱼ - μⱼ)².</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Centroide:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">μₖ = (1 / nₖ) Σ xᵢ, para los elementos asignados al grupo k.</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Símbolos:</span> K = número de grupos, μₖ = centroide del grupo y nₖ = cantidad de observaciones asignadas.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Procedimiento:</span> Elegir K, inicializar centroides, asignar cada dato al centroide más cercano, recalcular los centroides y repetir hasta que las asignaciones se estabilicen.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Ejemplo:</span> Agrupar estudiantes según sus calificaciones y horas de estudio.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Interpretación:</span> Permite encontrar grupos o patrones. Es importante considerar la escala de las variables.</p>
)HTML"),
        QString::fromUtf8(R"HTML(
<h2>13. Correlación</h2>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Definición:</span> Mide la dirección y la intensidad de la relación lineal entre dos variables numéricas.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Coeficiente de Pearson:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">r = Σ[(xᵢ - x̄)(yᵢ - ȳ)] / √[Σ(xᵢ - x̄)² · Σ(yᵢ - ȳ)²].</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Símbolos:</span> r = coeficiente de correlación, xᵢ y yᵢ = observaciones, x̄ y ȳ = medias de las variables.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Procedimiento:</span> Calcular las medias de X y Y, obtener las desviaciones respecto a cada media, multiplicarlas y dividir su suma entre el producto de las dispersiones cuadráticas indicadas en la fórmula.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Ejemplo:</span> Si al comparar horas de estudio y calificaciones se obtiene r = 0.90, existe una asociación lineal positiva fuerte.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Interpretación:</span> El coeficiente toma valores entre -1 y 1. Cerca de 1 indica asociación positiva; cerca de -1, negativa; y cerca de 0, poca asociación lineal. Correlación no significa causalidad.</p>
)HTML"),
        QString::fromUtf8(R"HTML(
<h2>14. Covarianza</h2>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Definición:</span> Es una medida estadística que indica cómo varían conjuntamente dos variables numéricas.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Fórmula muestral:</span></p>
<div style="background-color:#e4f3f0; color:#174b50; border:1px solid #a8d9d1; border-left:5px solid #14a99b; border-radius:10px; padding:16px; margin:8px 0 18px; text-align:center; font-family:Cambria; font-size:19pt; font-weight:bold;">sxy = Σ[(xi - x̄)(yi - ȳ)] / (n - 1).</div>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Símbolos:</span> xi y yi son los valores emparejados; x̄ y ȳ son las medias de cada variable y n es el número de pares válidos.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Procedimiento:</span> Calcular las medias de ambas variables, multiplicar las diferencias de cada par respecto a sus medias, sumar los productos y dividir entre n - 1.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Ejemplo:</span> Al comparar horas de estudio y calificaciones, una covarianza positiva indica que ambas variables tienden a aumentar conjuntamente.</p>
<p><span style="color:#087f78; font-family:Georgia; font-size:16pt; font-weight:700;">Interpretación:</span> Un valor positivo indica variación en el mismo sentido; uno negativo indica variación en sentidos opuestos. Un valor cercano a cero indica poca variación lineal conjunta. Su magnitud depende de las unidades de las variables.</p>
)HTML")
    };

    QLabel *detalleConcepto = new QLabel;
    detalleConcepto->setWordWrap(true);
    detalleConcepto->setTextFormat(Qt::RichText);
    detalleConcepto->setTextInteractionFlags(Qt::TextSelectableByMouse);
    detalleConcepto->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    detalleConcepto->setStyleSheet(
        "QLabel { background:#ffffff; color:#263c47; padding:30px;"
        "border:1px solid #d9e4e6; border-left:5px solid #14a99b;"
        "border-radius:14px; font-family:'Segoe UI'; font-size:16px; }");

    auto mostrarConcepto = [selectorConceptos, detalleConcepto, explicaciones]() {
        int indice = selectorConceptos->currentRow();
        if (indice >= 0 && indice < explicaciones.size())
            detalleConcepto->setText(explicaciones[indice]);
    };

    QObject::connect(selectorConceptos,
            &QListWidget::currentRowChanged,
            conceptos,
            [mostrarConcepto](int) { mostrarConcepto(); });

    QScrollArea *areaDetalle = new QScrollArea;
    areaDetalle->setWidgetResizable(true);
    areaDetalle->setWidget(detalleConcepto);
    areaDetalle->setStyleSheet(
        "QScrollArea { background:#ffffff;"
        "border:1px solid #d9e4e6; border-radius:14px; }");

    QHBoxLayout *contenidoConceptos = new QHBoxLayout;
    contenidoConceptos->setSpacing(18);
    contenidoConceptos->addWidget(selectorConceptos);
    contenidoConceptos->addWidget(areaDetalle, 1);

    conceptosLayout->addWidget(tituloConceptos);
    conceptosLayout->addWidget(descripcionConceptos);
    conceptosLayout->addLayout(contenidoConceptos, 1);

    mostrarConcepto();

    // ===== FIN DE CONCEPTOS =====



    // ===== APARTADO DE GRAFICAS =====
    QWidget *graficas = new QWidget;
    QVBoxLayout *graficasLayout = new QVBoxLayout(graficas);
    graficasLayout->setContentsMargins(30, 25, 30, 25);
    graficasLayout->setSpacing(14);

    QLabel *tituloGraficas = new QLabel("Visualizacion de datos");
    tituloGraficas->setStyleSheet(
        "font-size:25px; font-weight:bold; color:white;"
        "background:qlineargradient(x1:0,y1:0,x2:1,y2:0,"
        "stop:0 #172b36,stop:1 #7256b5);"
        "padding:20px; border-radius:13px;");

    QLabel *descripcionGraficas = new QLabel(
        "Selecciona el tipo de grafica y las variables de tu tabla.");
    descripcionGraficas->setStyleSheet("color:#647783; font-size:14px;");

    QHBoxLayout *controlesGraficas = new QHBoxLayout;
    QComboBox *tipoGrafica = new QComboBox;
       tipoGrafica->addItems({
        "Histograma",
        "Caja y bigotes",
        "Dispersion XY",
        "Regresion lineal",
        "Agrupamiento K-means",
        "Matriz de correlacion"
    });

    QComboBox *variableX = new QComboBox;
    QComboBox *variableY = new QComboBox;

    QPushButton *actualizarGraficas = new QPushButton("Actualizar grafica");
    actualizarGraficas->setStyleSheet(
        "QPushButton { background:#7256b5; color:white; padding:11px 16px;"
        "border:0; border-radius:8px; font-weight:bold; }"
        "QPushButton:hover { background:#40358e; }");

    controlesGraficas->addWidget(new QLabel("Tipo:"));
    controlesGraficas->addWidget(tipoGrafica, 2);
    controlesGraficas->addWidget(new QLabel("Variable X:"));
    controlesGraficas->addWidget(variableX, 2);
    controlesGraficas->addWidget(new QLabel("Variable Y:"));
    controlesGraficas->addWidget(variableY, 2);
    controlesGraficas->addWidget(actualizarGraficas);

    QLabel *estadoGraficas = new QLabel;
    estadoGraficas->setStyleSheet("color:#647783; padding:4px;");

    GraficaCanvas *lienzoGrafica = new GraficaCanvas;

    QTableWidget *tablaCorrelacion = new QTableWidget;
    tablaCorrelacion->setStyleSheet(
        "QTableWidget { background:white; color:#263c47;"
        "gridline-color:#d9e4e6; border:1px solid #d9e4e6; }"
        "QHeaderView::section { background:#172b36; color:white;"
        "padding:9px; font-weight:bold; }");
    tablaCorrelacion->hide();


    auto cargarVariables = [tabla, variableX, variableY]() {
        QString anteriorX = variableX->currentText();
        QString anteriorY = variableY->currentText();
        variableX->clear();
        variableY->clear();

        for (int c = 0; c < tabla->columnCount(); ++c) {
            QString nombre = tabla->horizontalHeaderItem(c)
                ? tabla->horizontalHeaderItem(c)->text()
                : QString("Variable %1").arg(c + 1);
            variableX->addItem(nombre);
            variableY->addItem(nombre);
        }

        int ix = variableX->findText(anteriorX);
        int iy = variableY->findText(anteriorY);
        if (ix >= 0) variableX->setCurrentIndex(ix);
        if (iy >= 0) variableY->setCurrentIndex(iy);
        if (variableY->count() > 1 && variableY->currentIndex() == 0)
            variableY->setCurrentIndex(1);
    };

    auto dibujarGrafica = [tabla, tipoGrafica, variableX, variableY,
                           lienzoGrafica, estadoGraficas, tablaCorrelacion]() {
        int modo = tipoGrafica->currentIndex();

        if (modo == 5) {
            lienzoGrafica->hide();
            tablaCorrelacion->show();

            QVector<int> columnas;
            QStringList nombres;

            for (int col = 0; col < tabla->columnCount(); ++col) {
                bool numerica = false;
                for (int fila = 0; fila < tabla->rowCount(); ++fila) {
                    auto item = tabla->item(fila, col);
                    if (item) {
                        bool ok = false;
                        item->text().trimmed().toDouble(&ok);
                        if (ok) { numerica = true; break; }
                    }
                }
                if (numerica) {
                    columnas.append(col);
                    nombres.append(tabla->horizontalHeaderItem(col)
                        ? tabla->horizontalHeaderItem(col)->text()
                        : QString("Variable %1").arg(col + 1));
                }
            }

            int n = columnas.size();
            tablaCorrelacion->clear();
            tablaCorrelacion->setRowCount(n);
            tablaCorrelacion->setColumnCount(n);
            tablaCorrelacion->setHorizontalHeaderLabels(nombres);
            tablaCorrelacion->setVerticalHeaderLabels(nombres);

            for (int i = 0; i < n; ++i) {
                for (int j = 0; j < n; ++j) {
                    double sx=0, sy=0, sxx=0, syy=0, sxy=0;
                    int cantidad=0;

                    for (int fila=0; fila<tabla->rowCount(); ++fila) {
                        auto ix=tabla->item(fila,columnas[i]);
                        auto iy=tabla->item(fila,columnas[j]);
                        if (!ix || !iy) continue;

                        bool okX=false, okY=false;
                        double x=ix->text().trimmed().toDouble(&okX);
                        double y=iy->text().trimmed().toDouble(&okY);
                        if (!okX || !okY) continue;

                        sx+=x; sy+=y; sxx+=x*x;
                        syy+=y*y; sxy+=x*y; ++cantidad;
                    }

                    QString resultado="--";
                    double dx=cantidad*sxx-sx*sx;
                    double dy=cantidad*syy-sy*sy;
                    double den=std::sqrt(dx*dy);

                    if (cantidad>=2 && den>0) {
                        double r=(cantidad*sxy-sx*sy)/den;
                        resultado=QString::number(r,'f',3);
                    }

                    auto celda=new QTableWidgetItem(resultado);
                    celda->setTextAlignment(Qt::AlignCenter);
                    tablaCorrelacion->setItem(i,j,celda);
                }
            }

            estadoGraficas->setText(
                QString("Matriz de correlacion: %1 variables numericas").arg(n));
            return;
        }

        tablaCorrelacion->hide();
        lienzoGrafica->show();

        QVector<double> valoresX, valoresY;
        int cx = variableX->currentIndex();
        int cy = variableY->currentIndex();

        if (cx < 0 || cx >= tabla->columnCount()) {
            estadoGraficas->setText("Agrega una variable para comenzar.");
            lienzoGrafica->actualizar({}, {}, modo);
            return;
        }

        for (int f = 0; f < tabla->rowCount(); ++f) {
            QTableWidgetItem *ix = tabla->item(f, cx);
            if (!ix) continue;

            bool okX = false;
            double vx = ix->text().trimmed().toDouble(&okX);
            if (!okX) continue;

            if (modo >= 2 && modo <= 4) {
                if (cy < 0 || cy >= tabla->columnCount()) continue;
                QTableWidgetItem *iy = tabla->item(f, cy);
                if (!iy) continue;
                bool okY = false;
                double vy = iy->text().trimmed().toDouble(&okY);
                if (!okY) continue;
                valoresX.append(vx);
                valoresY.append(vy);
            } else {
                valoresX.append(vx);
            }
        }

        lienzoGrafica->actualizar(valoresX, valoresY, modo);
        estadoGraficas->setText(
            QString("Datos numericos utilizados: %1").arg(valoresX.size()));
    };

    QObject::connect(tipoGrafica,
        qOverload<int>(&QComboBox::currentIndexChanged),
        graficas, [dibujarGrafica](int) { dibujarGrafica(); });

    QObject::connect(variableX,
        qOverload<int>(&QComboBox::currentIndexChanged),
        graficas, [dibujarGrafica](int) { dibujarGrafica(); });

    QObject::connect(variableY,
        qOverload<int>(&QComboBox::currentIndexChanged),
        graficas, [dibujarGrafica](int) { dibujarGrafica(); });

    QObject::connect(actualizarGraficas, &QPushButton::clicked,
        graficas, [cargarVariables, dibujarGrafica]() {
            cargarVariables();
            dibujarGrafica();
        });

    cargarVariables();
    dibujarGrafica();

    graficasLayout->addWidget(tituloGraficas);
    graficasLayout->addWidget(descripcionGraficas);
    graficasLayout->addLayout(controlesGraficas);
    graficasLayout->addWidget(estadoGraficas);
    graficasLayout->addWidget(tablaCorrelacion, 1);
    graficasLayout->addWidget(lienzoGrafica, 1);
    // ===== FIN DE GRAFICAS =====


    // ===== VISOR DE CODIGO FUENTE =====
    QWidget *codigoFuente = new QWidget;
    QVBoxLayout *codigoLayout = new QVBoxLayout(codigoFuente);

    QLabel *tituloCodigo = new QLabel("Código fuente de STATLAB C++");
    tituloCodigo->setStyleSheet(
    "font-size:25px; font-weight:bold; color:white;"
    "background:qlineargradient(x1:0,y1:0,x2:1,y2:0,"
    "stop:0 #172b36,stop:1 #7256b5);"
    "padding:20px 24px; border-radius:13px;"
);
tituloCodigo->setMinimumHeight(75);
tituloCodigo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
tituloCodigo->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    QLabel *descripcionCodigo = new QLabel(
        "Consulta el contenido real del archivo principal del programa.");
    descripcionCodigo->setStyleSheet(
        "font-size:13px; color:#71838b;");

    QTextEdit *visorCodigo = new QTextEdit;
    visorCodigo->setReadOnly(true);
    visorCodigo->setLineWrapMode(QTextEdit::NoWrap);
    visorCodigo->setStyleSheet(
        "QTextEdit { background:#ffffff; color:#243653;"
        "border:1px solid #d5e9e6; border-radius:10px;"
        "padding:12px; font-family:monospace; font-size:12px; }");

    QStringList rutasCodigo = {
        "main.cpp",
        "../main.cpp",
        QApplication::applicationDirPath() + "/../main.cpp"
    };

    QFile archivoCodigo;
    bool codigoCargado = false;

    for (const QString &ruta : rutasCodigo) {
        archivoCodigo.setFileName(ruta);

        if (archivoCodigo.open(QIODevice::ReadOnly | QIODevice::Text)) {
            visorCodigo->setPlainText(
                QString::fromUtf8(archivoCodigo.readAll()));
            archivoCodigo.close();
            codigoCargado = true;
            break;
        }
    }

    if (!codigoCargado) {
        visorCodigo->setPlainText(
            "No se pudo localizar main.cpp. "
            "Ejecuta el programa desde la carpeta STATLAB_CPP.");
    }

    codigoLayout->addWidget(tituloCodigo);
    codigoLayout->addWidget(descripcionCodigo);
    codigoLayout->addWidget(visorCodigo, 1);
    // ===== FIN DEL VISOR =====


    // ===== CONFIGURACIÓN =====
    QWidget *configuracion = new QWidget;
    configuracion->setStyleSheet("background:#f3f6fb;");

    QVBoxLayout *configLayout = new QVBoxLayout(configuracion);
    configLayout->setContentsMargins(30, 26, 30, 26);
    configLayout->setSpacing(17);

    QLabel *tituloConfig = new QLabel("Configuración");
    tituloConfig->setStyleSheet(
    "font-size:25px; font-weight:bold; color:white;"
    "background:qlineargradient(x1:0,y1:0,x2:1,y2:0,"
    "stop:0 #172b36,stop:1 #7256b5);"
    "padding:20px 24px; border-radius:13px;"
);
tituloConfig->setMinimumHeight(75);
tituloConfig->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
tituloConfig->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    QLabel *subtituloConfig = new QLabel(
        "Personaliza el comportamiento de STATLAB C++.");
    subtituloConfig->setStyleSheet(
        "font-size:14px; color:#71828d;");

    QWidget *panelPreferencias = new QWidget;
    panelPreferencias->setStyleSheet(
        "background:white; border:1px solid #dce6ed;"
        "border-radius:13px;");

    QVBoxLayout *preferenciasLayout =
        new QVBoxLayout(panelPreferencias);
    preferenciasLayout->setContentsMargins(22, 19, 22, 19);
    preferenciasLayout->setSpacing(12);

    QLabel *tituloPreferencias = new QLabel("Preferencias generales");
    tituloPreferencias->setStyleSheet(
        "font-size:18px; font-weight:bold; color:#173746;"
        "border:none;");

    QLabel *descripcionPreferencias = new QLabel(
        "Controla cómo se realizan algunas acciones con tus datos.");
    descripcionPreferencias->setWordWrap(true);
    descripcionPreferencias->setStyleSheet(
        "font-size:13px; color:#71828d; border:none;");

    QCheckBox *confirmarLimpieza = new QCheckBox(
        "Solicitar confirmación antes de limpiar la tabla");
    confirmarLimpieza->setChecked(true);
    confirmarLimpieza->setCursor(Qt::PointingHandCursor);
    confirmarLimpieza->setStyleSheet(
        "QCheckBox { color:#304957; font-size:14px;"
        "spacing:10px; border:none; padding:8px 0; }"
        "QCheckBox::indicator { width:19px; height:19px; }"
        "QCheckBox::indicator:checked { background:#119b91;"
        "border:1px solid #119b91; border-radius:4px; }"
        "QCheckBox::indicator:unchecked { background:white;"
        "border:1px solid #aebfc9; border-radius:4px; }");

    QObject::connect(confirmarLimpieza, &QCheckBox::toggled,
        [&confirmarAntesDeLimpiar](bool activado) {
            confirmarAntesDeLimpiar = activado;
        });

    preferenciasLayout->addWidget(tituloPreferencias);
    preferenciasLayout->addWidget(descripcionPreferencias);
    preferenciasLayout->addSpacing(5);
    preferenciasLayout->addWidget(confirmarLimpieza);

   // Selector de decimales para los resultados
   QWidget *filaDecimales = new QWidget;
   filaDecimales->setStyleSheet("background:transparent; border:none;");

   QHBoxLayout *decimalesLayout = new QHBoxLayout(filaDecimales);
   decimalesLayout->setContentsMargins(0, 5, 0, 5);

   QLabel *etiquetaDecimales =
       new QLabel("Decimales en los resultados:");

   etiquetaDecimales->setStyleSheet(
       "color:#304957; font-size:14px; border:none;");

   QSpinBox *selectorDecimales = new QSpinBox;
   selectorDecimales->setRange(0, 6);
   selectorDecimales->setValue(4);
   selectorDecimales->setFixedWidth(85);
   selectorDecimales->setStyleSheet(
       "QSpinBox { background:white; color:#173746;"
       "border:1px solid #b8d4d5; border-radius:7px;"
       "padding:7px; font-size:14px; }"
       "QSpinBox::up-button, QSpinBox::down-button {"
       "width:18px; }");

   QObject::connect(
       selectorDecimales,
       QOverload<int>::of(&QSpinBox::valueChanged),
       [&decimalesResultados](int valor) {
           decimalesResultados = valor;
       });

   decimalesLayout->addWidget(etiquetaDecimales);
   decimalesLayout->addStretch();
   decimalesLayout->addWidget(selectorDecimales);

   preferenciasLayout->addWidget(filaDecimales);

    QWidget *panelAcerca = new QWidget;
    panelAcerca->setStyleSheet(
        "background:white; border:1px solid #dce6ed;"
        "border-radius:13px;");

    QVBoxLayout *acercaLayout = new QVBoxLayout(panelAcerca);
    acercaLayout->setContentsMargins(22, 19, 22, 19);
    acercaLayout->setSpacing(9);

    QLabel *tituloAcerca = new QLabel("Acerca de STATLAB C++");
    tituloAcerca->setStyleSheet(
        "font-size:18px; font-weight:bold; color:#173746;"
        "border:none;");

    QLabel *textoAcerca = new QLabel(
        "Laboratorio interactivo de estadística descriptiva.\\n"
        "Herramienta desarrollada en C++ y Qt para organizar datos, "
        "realizar cálculos estadísticos y visualizar resultados.");
    textoAcerca->setWordWrap(true);
    textoAcerca->setStyleSheet(
        "font-size:13px; color:#607783; border:none;");

    QLabel *versionAcerca = new QLabel("STATLAB C++  |  Versión 1.0");
    versionAcerca->setStyleSheet(
        "font-size:12px; font-weight:bold; color:#119b91;"
        "border:none;");

    acercaLayout->addWidget(tituloAcerca);
    acercaLayout->addWidget(textoAcerca);
    acercaLayout->addWidget(versionAcerca);

    configLayout->addWidget(tituloConfig);
    configLayout->addWidget(subtituloConfig);
    configLayout->addWidget(panelPreferencias);
    configLayout->addWidget(panelAcerca);
    configLayout->addStretch();

    // ===== FIN DE CONFIGURACIÓN =====


    // ===== WIDGET CENTRO DE RESULTADOS =====
    QWidget *centroResultados = new QWidget;
    centroResultados->setStyleSheet("background:#f3f6fb;");

    QVBoxLayout *centroLayout = new QVBoxLayout(centroResultados);
    centroLayout->setContentsMargins(28, 25, 28, 25);
    centroLayout->setSpacing(14);

    QLabel *tituloCentro = new QLabel("Centro de Resultados");
    tituloCentro->setStyleSheet(
    "font-size:25px; font-weight:bold; color:white;"
    "background:qlineargradient(x1:0,y1:0,x2:1,y2:0,"
    "stop:0 #172b36,stop:1 #7256b5);"
    "padding:20px 24px; border-radius:13px;"
);
tituloCentro->setMinimumHeight(75);
tituloCentro->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
tituloCentro->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    QLabel *descripcionCentro = new QLabel(
        "Selecciona la información que deseas preparar para exportar.");
    descripcionCentro->setStyleSheet("color:#647783;");

    QLabel *tituloContenido = new QLabel("CONTENIDO");
    tituloContenido->setStyleSheet(
        "font-size:13px; font-weight:bold; color:#168d86;");

    QCheckBox *incluirDatos = new QCheckBox("Tabla completa de Mis Datos");
    QCheckBox *incluirEstadisticas =
        new QCheckBox("Resultados de Analizar Todo");
    QCheckBox *incluirGrafica =
        new QCheckBox("Gráfica o matriz de correlación");

    incluirDatos->setChecked(true);
    incluirEstadisticas->setChecked(true);
    incluirGrafica->setChecked(false);

    QString estiloChecks =
        "QCheckBox { color:#263c47; font-size:14px; spacing:9px; }"
        "QCheckBox::indicator { width:17px; height:17px; }";

    incluirDatos->setStyleSheet(estiloChecks);
    incluirEstadisticas->setStyleSheet(estiloChecks);
    incluirGrafica->setStyleSheet(estiloChecks);

    QLabel *tituloFormato = new QLabel("FORMATO DE EXPORTACIÓN");
    tituloFormato->setStyleSheet(
        "font-size:13px; font-weight:bold; color:#168d86;");

    QButtonGroup *grupoFormato = new QButtonGroup(centroResultados);

    QRadioButton *formatoExcel = new QRadioButton("Excel\n.xlsx");
    QRadioButton *formatoPDF = new QRadioButton("Documento PDF\n.pdf");
    QRadioButton *formatoPNG = new QRadioButton("Imagen PNG\n.png");
    QRadioButton *formatoJPG = new QRadioButton("Imagen JPG\n.jpg");
    QRadioButton *formatoSVG = new QRadioButton("Imagen SVG\n.svg");
    QRadioButton *formatoZIP = new QRadioButton("Archivo ZIP\n.zip");

    QList<QRadioButton*> opcionesFormato = {
        formatoExcel, formatoPDF, formatoPNG,
        formatoJPG, formatoSVG, formatoZIP
    };

    formatoExcel->setIcon(QApplication::style()->standardIcon(QStyle::SP_FileIcon));
    formatoPDF->setIcon(QApplication::style()->standardIcon(QStyle::SP_MessageBoxInformation));
    formatoPNG->setIcon(QApplication::style()->standardIcon(QStyle::SP_FileDialogContentsView));
    formatoJPG->setIcon(QApplication::style()->standardIcon(QStyle::SP_FileDialogListView));
    formatoSVG->setIcon(QApplication::style()->standardIcon(QStyle::SP_FileDialogDetailedView));
    formatoZIP->setIcon(QApplication::style()->standardIcon(QStyle::SP_DirIcon));

    for (QRadioButton *opcion : opcionesFormato) {
        opcion->setIconSize(QSize(32, 32));
    }


    QGridLayout *formatosLayout = new QGridLayout;
    formatosLayout->setContentsMargins(5, 5, 5, 5);
    formatosLayout->setHorizontalSpacing(22);
    formatosLayout->setVerticalSpacing(12);

    QStringList fondosTarjetas = {
        "#edf5ff", "#fff0f0", "#eaf8f5",
        "#f5efff", "#fff7e8", "#edf2f7"
    };

    QStringList bordesTarjetas = {
        "#4388c7", "#d66b6b", "#249b83",
        "#9270c9", "#d29a3d", "#647d91"
    };

    for (int i = 0; i < opcionesFormato.size(); ++i) {
        QString estilo =
            "QRadioButton { background:" + fondosTarjetas[i] +
            "; color:#263c47; border:1px solid " + bordesTarjetas[i] +
            "; border-radius:12px; padding:12px;"
            " min-height:58px; font-size:13px; font-weight:600; spacing:8px; }"
            "QRadioButton:hover { border:2px solid " + bordesTarjetas[i] + "; }"
            "QRadioButton:checked { border:3px solid " + bordesTarjetas[i] +
            "; background:#ffffff; }"
            "QRadioButton::indicator { width:15px; height:15px; }"
            "QRadioButton::indicator:checked { background:" +
            bordesTarjetas[i] + "; border:2px solid " +
            bordesTarjetas[i] + "; border-radius:8px; }";

        opcionesFormato[i]->setMinimumHeight(82);
        opcionesFormato[i]->setStyleSheet(estilo);
        grupoFormato->addButton(opcionesFormato[i]);
        formatosLayout->addWidget(opcionesFormato[i], i / 2, i % 2);
    }

    formatosLayout->setColumnStretch(0, 1);
    formatosLayout->setColumnStretch(1, 1);

    formatoExcel->setChecked(true);

    QWidget *contenedorFormatos = new QWidget;
    contenedorFormatos->setStyleSheet(
        "background:white; border:1px solid #d7e5e4; border-radius:9px;");
    contenedorFormatos->setLayout(formatosLayout);

    QLabel *tituloVistaPrevia = new QLabel("VISTA PREVIA");
    tituloVistaPrevia->setStyleSheet(
        "font-size:13px; font-weight:bold; color:#168d86;");

    QTextEdit *vistaPrevia = new QTextEdit;
    vistaPrevia->setReadOnly(true);
    vistaPrevia->setMinimumHeight(190);
    vistaPrevia->setStyleSheet(
        "QTextEdit { background:white; color:#263c47;"
        "border:1px solid #d7e5e4; border-left:4px solid #168d86;"
        "border-radius:9px; padding:12px; font-size:13px; }");

    QPushButton *actualizarVistaPrevia =
        new QPushButton("Actualizar vista previa");
    actualizarVistaPrevia->setStyleSheet(estiloBoton);

    auto generarVistaPrevia =
        [tabla, resultados, tipoGrafica, incluirDatos,
         incluirEstadisticas, incluirGrafica, grupoFormato,
         vistaPrevia]() {

        QStringList lineas;
        lineas << "STATLAB C++ — Centro de Resultados";
        lineas << "";

        if (incluirDatos->isChecked()) {
            lineas << "TABLA DE DATOS";
            lineas << QString("Filas: %1 | Columnas: %2")
                          .arg(tabla->rowCount())
                          .arg(tabla->columnCount());
            lineas << "";
        }

        if (incluirEstadisticas->isChecked()) {
            lineas << "RESULTADOS ESTADÍSTICOS";
            lineas << QString("Variables analizadas: %1")
                          .arg(resultados->rowCount());
            lineas << "";
        }

        if (incluirGrafica->isChecked()) {
            lineas << "GRÁFICA O MATRIZ";
            lineas << QString("Tipo seleccionado: %1")
                          .arg(tipoGrafica->currentText());
            lineas << "";
        }

        if (!incluirDatos->isChecked() &&
            !incluirEstadisticas->isChecked() &&
            !incluirGrafica->isChecked()) {
            lineas << "No has seleccionado ningún contenido.";
        }

        lineas << "Formato elegido: " + grupoFormato->checkedButton()->text();

        vistaPrevia->setPlainText(lineas.join("\n"));
    };

    QObject::connect(actualizarVistaPrevia,
                     &QPushButton::clicked,
                     generarVistaPrevia);

    QObject::connect(incluirDatos, &QCheckBox::toggled,
                     generarVistaPrevia);
    QObject::connect(incluirEstadisticas, &QCheckBox::toggled,
                     generarVistaPrevia);
    QObject::connect(incluirGrafica, &QCheckBox::toggled,
                     generarVistaPrevia);
    for (QRadioButton *opcion : opcionesFormato) {
        QObject::connect(opcion, &QRadioButton::toggled,
                         [generarVistaPrevia](bool seleccionado) {
            if (seleccionado)
                generarVistaPrevia();
        });
    }

    centroLayout->addWidget(tituloCentro);
    centroLayout->addWidget(descripcionCentro);
    centroLayout->addWidget(tituloContenido);
    centroLayout->addWidget(incluirDatos);
    centroLayout->addWidget(incluirEstadisticas);
    centroLayout->addWidget(incluirGrafica);
    centroLayout->addWidget(tituloFormato);
    centroLayout->addWidget(contenedorFormatos);
    centroLayout->addWidget(tituloVistaPrevia);
    centroLayout->addWidget(vistaPrevia);
    centroLayout->addWidget(actualizarVistaPrevia);
    centroLayout->addStretch();

    generarVistaPrevia();
    // ===== FIN WIDGET CENTRO DE RESULTADOS =====

 // RESTO DE LAS VISTAS
    QVector<QWidget*> paginas = {
        inicio,
        datos,
        centroResultados,
	analizar,

        individual,
        conceptos,
        graficas,
        codigoFuente,
        configuracion
    };

    for (QWidget *pagina : paginas)
        vistas->addWidget(pagina);

    principal->addWidget(menu);
    principal->addWidget(vistas, 1);

    ventana.setCentralWidget(central);
    ventana.setStyleSheet("QMainWindow { background:#f1f4fb; }");

    botones[0]->setChecked(true);
    ventana.show();

    return app.exec();
}
