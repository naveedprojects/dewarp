#ifndef SLIDER_PANEL_H
#define SLIDER_PANEL_H

#include <QWidget>
#include <QSlider>
#include <QLabel>
#include <QComboBox>
#include <QMap>
#include <QString>

namespace dewarp {

/**
 * A labeled slider widget with value display.
 */
class ParamSlider : public QWidget {
    Q_OBJECT

public:
    ParamSlider(
        const QString& name,
        float minVal,
        float maxVal,
        float defaultVal,
        float step = 0.01f,
        QWidget* parent = nullptr
    );

    float getValue() const;
    void setValue(float value);
    QString getName() const { return m_name; }

signals:
    void valueChanged(float value);

private slots:
    void onSliderChanged(int value);

private:
    QString m_name;
    float m_minVal;
    float m_maxVal;
    float m_step;
    int m_scale;

    QSlider* m_slider;
    QLabel* m_valueLabel;
};

/**
 * Panel containing all parameter sliders.
 */
class SliderPanel : public QWidget {
    Q_OBJECT

public:
    explicit SliderPanel(QWidget* parent = nullptr);

    /**
     * Get all current parameter values.
     */
    QMap<QString, float> getParams() const;

    /**
     * Set parameter values.
     */
    void setParams(const QMap<QString, float>& params);

signals:
    /**
     * Emitted when any parameter changes.
     */
    void paramsChanged(const QMap<QString, float>& params);

private slots:
    void onParamChanged(float value);
    void onPresetChanged(const QString& presetName);
    void onResetClicked();
    void onExportClicked();

private:
    void setupUi();
    void updateParamsDisplay();
    QString generateCppScript(const QMap<QString, float>& params);
    QString generateCMakeLists();

    QMap<QString, ParamSlider*> m_sliders;
    QLabel* m_paramsLabel;
    QComboBox* m_presetCombo;
};

} // namespace dewarp

#endif // SLIDER_PANEL_H
