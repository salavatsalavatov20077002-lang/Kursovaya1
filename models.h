#ifndef MODELS_H
#define MODELS_H

#include <string>
#include <stdexcept>
#include <sstream>
#include <iomanip>

namespace clinic {

struct Date {
    int day{1}, month{1}, year{2000};

    bool isValid() const {
        if (year < 1900 || month < 1 || month > 12 || day < 1)
            return false;

        static const int days[] =
            {31,28,31,30,31,30,31,31,30,31,30,31};

        int maxDay = days[month - 1];

        if (month == 2 &&
            (year % 400 == 0 ||
             (year % 4 == 0 && year % 100 != 0)))
            maxDay = 29;

        return day <= maxDay;
    }

    std::string toString() const {
        std::ostringstream s;
        s << std::setfill('0') << std::setw(2) << day << '.'
          << std::setw(2) << month << '.' << year;
        return s.str();
    }

    int weekday() const {
        int y = year, m = month;

        if (m < 3) {
            m += 12;
            --y;
        }

        int k = y % 100;
        int j = y / 100;
        int h = (day + 13 * (m + 1) / 5 +
                 k + k / 4 + j / 4 + 5 * j) % 7;

        return (h + 5) % 7;
    }

    bool operator<(const Date& o) const {
        if (year != o.year) return year < o.year;
        if (month != o.month) return month < o.month;
        return day < o.day;
    }
};

inline bool sameDate(const Date& a, const Date& b) {
    return a.day == b.day &&
           a.month == b.month &&
           a.year == b.year;
}

enum class Role {
    Admin,
    Doctor,
    Registrar
};

inline std::string roleToString(Role r) {
    switch (r) {
        case Role::Admin: return "Администратор";
        case Role::Doctor: return "Врач";
        case Role::Registrar: return "Регистратор";
    }
    return "Неизвестно";
}

enum class AppointmentStatus {
    Planned,
    Completed,
    Cancelled
};

inline std::string statusToString(AppointmentStatus s) {
    switch (s) {
        case AppointmentStatus::Planned: return "Запланирован";
        case AppointmentStatus::Completed: return "Завершён";
        case AppointmentStatus::Cancelled: return "Отменён";
    }
    return "Неизвестно";
}

inline AppointmentStatus statusFromString(const std::string& s) {
    if (s == "Завершён" || s == "Completed")
        return AppointmentStatus::Completed;

    if (s == "Отменён" || s == "Cancelled")
        return AppointmentStatus::Cancelled;

    return AppointmentStatus::Planned;
}

class Person {
protected:
    int id;
    std::string fullName, phone, email;

public:
    Person(int i, const std::string& n,
           const std::string& p = "",
           const std::string& e = "")
        : id(i), fullName(n), phone(p), email(e) {
        if (i <= 0 || n.empty())
            throw std::invalid_argument(
                "Некорректные данные человека");
    }

    virtual ~Person() = default;

    int getId() const { return id; }
    std::string getName() const { return fullName; }
    std::string getPhone() const { return phone; }
    std::string getEmail() const { return email; }

    virtual std::string getInfo() const = 0;
};

class Patient : public Person {
    Date birthDate;

public:
    Patient(int i, const std::string& n, Date d,
            const std::string& p,
            const std::string& e = "")
        : Person(i, n, p, e), birthDate(d) {
        if (!d.isValid())
            throw std::invalid_argument(
                "Некорректная дата рождения");
    }

    Date getBirthDate() const {
        return birthDate;
    }

    std::string getInfo() const override {
        return "Пациент: " + fullName +
               ", дата рождения: " + birthDate.toString() +
               ", телефон: " + phone +
               ", email: " + email;
    }
};

class Employee : public Person {
protected:
    std::string position;

public:
    Employee(int i, const std::string& n,
             const std::string& pos,
             const std::string& p = "",
             const std::string& e = "")
        : Person(i, n, p, e), position(pos) {}
};

class MedicalStaff : public Employee {
public:
    MedicalStaff(int i, const std::string& n,
                 const std::string& pos,
                 const std::string& p = "",
                 const std::string& e = "")
        : Employee(i, n, pos, p, e) {}
};

class Doctor : public MedicalStaff {
    std::string specialization;

public:
    Doctor(int i, const std::string& n,
           const std::string& spec,
           const std::string& p = "",
           const std::string& e = "")
        : MedicalStaff(i, n, "Врач", p, e),
          specialization(spec) {}

    std::string getSpecialization() const {
        return specialization;
    }

    std::string getInfo() const override {
        return "Врач: " + fullName +
               ", специализация: " + specialization +
               ", телефон: " + phone +
               ", email: " + email;
    }
};

struct DoctorSchedule {
    int doctorId{};
    std::string days{"Понедельник-Пятница"};
    std::string startTime{"09:00"};
    std::string endTime{"17:00"};
};

struct Appointment {
    int id{}, patientId{}, doctorId{};
    Date date;
    std::string startTime;
    int durationMin{30};
    AppointmentStatus status{AppointmentStatus::Planned};
};

struct MedicalRecord {
    int id{}, patientId{}, doctorId{}, appointmentId{};
    Date date;
    std::string complaints, diagnosis, recommendations;
};

struct Prescription {
    int id{}, patientId{}, doctorId{}, recordId{};
    Date date;
    std::string name, dosage, instructions;
};

struct Payment {
    int id{}, patientId{};
    double amount{};
    Date date;
    std::string service;
};

struct UserAccount {
    std::string login, password;
    Role role{Role::Registrar};
    int doctorId{0};
};

}

#endif