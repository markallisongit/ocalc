#pragma once
#include <QObject>
#include <QStringList>
#include <QVector>

class Backend : public QObject {
  Q_OBJECT
  Q_PROPERTY(int mode MEMBER mode NOTIFY changed)
  Q_PROPERTY(QString display READ display NOTIFY changed)
  Q_PROPERTY(QString expression READ expression NOTIFY changed)
  Q_PROPERTY(bool degrees MEMBER degrees NOTIFY changed)
  Q_PROPERTY(bool stored MEMBER stored NOTIFY changed)
  Q_PROPERTY(QStringList history MEMBER history NOTIFY changed)
  Q_PROPERTY(int category MEMBER category NOTIFY changed)
  Q_PROPERTY(int from MEMBER from NOTIFY changed)
  Q_PROPERTY(int to MEMBER to NOTIFY changed)
  Q_PROPERTY(QStringList units READ units NOTIFY unitsChanged)
  Q_PROPERTY(bool reverse MEMBER reverse NOTIFY changed)
  Q_PROPERTY(QStringList names READ names NOTIFY unitsChanged)
  Q_PROPERTY(QString output READ output NOTIFY changed)
public:
  explicit Backend(const QString &settingsPath = {}, QObject *parent = nullptr);
  int mode = 0, category = 0, from = 0, to = 1;
  bool degrees = true, stored = false;
  QStringList history;
  QString display() const;
  QString expression() const;
  QStringList units() const;
  bool reverse = false;
  QStringList names() const;
  QString output() const;
  Q_INVOKABLE void editSide(bool bottom);
  Q_INVOKABLE void select(int field, int index);
  Q_INVOKABLE void press(QString key);
  Q_INVOKABLE void copy();
  Q_INVOKABLE void paste();
  Q_INVOKABLE void recall(int index);
signals:
  void changed();
  void unitsChanged();

private:
  struct Step {
    double left;
    QString op;
  };
  struct State {
    QString entry = "0", caption;
    QVector<Step> pending;
    bool typing = false, waiting = false, error = false;
    Step repeat{0, {}};
  };
  State states[3];
  double memory = 0;
  QStringList results;
  QString m_settingsPath;
  double converted() const;
  void saveState() const;
  void process(QString key);
  void enter(double value);
};
