#include "clinic.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <filesystem>
#include <limits>
#include <cctype>
#include <cmath>
namespace clinic {
namespace {
std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> v;
    std::stringstream s(line);
    std::string x;
    while (std::getline(s, x, ';')) v.push_back(x);
    return v;
}
template<class T>
int nextId(const T& v) {
    int n = 1;
    for (const auto& x : v) n = std::max(n, x.id + 1);
    return n;
}
int nextPatientId(const std::vector<Patient>& v) {
    int n = 1;
    for (const auto& x : v) n = std::max(n, x.getId() + 1);
    return n;
}
bool existsPatient(int id) {
    const auto& v = Database::instance().getPatients();
    return std::any_of(v.begin(), v.end(),
        [&](const Patient& p) { return p.getId() == id; });
}
bool existsDoctor(int id) {
    const auto& v = Database::instance().getDoctors();
    return std::any_of(v.begin(), v.end(),
        [&](const Doctor& d) { return d.getId() == id; });
}
bool validTime(const std::string& t) {
    if (t.size() != 5 || t[2] != ':') return false;
    for (int i : {0, 1, 3, 4}) {
        if (!std::isdigit(static_cast<unsigned char>(t[i])))
            return false;
    }
    int h = std::stoi(t.substr(0, 2));
    int m = std::stoi(t.substr(3, 2));
    return h < 24 && m < 60;
}
int toMinutes(const std::string& t) {
    return std::stoi(t.substr(0, 2)) * 60 +
           std::stoi(t.substr(3, 2));
}
bool overlap(int a, int ad, int b, int bd) {
    return a < b + bd && b < a + ad;
}
}
// ==================== DATABASE ====================
Database& Database::instance() {
    static Database d;
    return d;
}
void Database::load() {
    std::filesystem::create_directories("data");
    patients.clear();
    doctors.clear();
    schedules.clear();
    appointments.clear();
    records.clear();
    prescriptions.clear();
    payments.clear();
    auto loadLines = [](const std::string& path, auto fn) {
        std::ifstream f(path);
        std::string line;
        while (std::getline(f, line)) {
            if (line.empty()) continue;
            try {
                fn(split(line));
            }
            catch (const std::exception&) {
                std::cerr << "Пропущена повреждённая строка в "
                          << path << "\n";
            }
        }
    };
    doctors.emplace_back(1, "Иванов Иван Иванович",
        "Терапевт", "+375291110001", "ivanov@clinic.by");
    doctors.emplace_back(2, "Петров Пётр Петрович",
        "Хирург", "+375291110002", "petrov@clinic.by");
    doctors.emplace_back(3, "Сидорова Анна Викторовна",
        "Кардиолог", "+375291110003", "sidorova@clinic.by");
    doctors.emplace_back(4, "Козлов Дмитрий Сергеевич",
        "Невролог", "+375291110004", "kozlov@clinic.by");
    doctors.emplace_back(5, "Смирнова Елена Андреевна",
        "Педиатр", "+375291110005", "smirnova@clinic.by");
    for (int i = 1; i <= 5; ++i) {
        schedules.push_back({
            i, "Понедельник-Пятница", "09:00", "17:00"
        });
    }
    loadLines("data/patients.txt", [&](const auto& f) {
        if (f.size() >= 6) {
            Date d{
                std::stoi(f[1]),
                std::stoi(f[2]),
                std::stoi(f[3])
            };
            patients.emplace_back(
                std::stoi(f[0]),
                f[4],
                d,
                f[5],
                f.size() > 6 ? f[6] : ""
            );
        }
    });
    loadLines("data/appointments.txt", [&](const auto& f) {
        if (f.size() >= 7) {
            Appointment a;
            a.id = std::stoi(f[0]);
            a.patientId = std::stoi(f[1]);
            a.doctorId = std::stoi(f[2]);
            a.date = {
                std::stoi(f[3]),
                std::stoi(f[4]),
                std::stoi(f[5])
            };
            a.startTime = f[6];
            a.durationMin = f.size() > 7 ? std::stoi(f[7]) : 30;
            a.status = f.size() > 8
                ? statusFromString(f[8])
                : AppointmentStatus::Planned;
            if (a.date.isValid() &&
                validTime(a.startTime) &&
                existsPatient(a.patientId) &&
                existsDoctor(a.doctorId)) {
                appointments.push_back(a);
            }
        }
    });
    loadLines("data/records.txt", [&](const auto& f) {
        MedicalRecord r;
        if (f.size() >= 10) {
            r.id = std::stoi(f[0]);
            r.patientId = std::stoi(f[1]);
            r.doctorId = std::stoi(f[2]);
            r.appointmentId = std::stoi(f[3]);
            r.date = {
                std::stoi(f[4]),
                std::stoi(f[5]),
                std::stoi(f[6])
            };
            r.complaints = f[7];
            r.diagnosis = f[8];
            r.recommendations = f[9];
        }
        else if (f.size() >= 4) {
            r.id = std::stoi(f[0]);
            r.patientId = std::stoi(f[1]);
            r.diagnosis = f[2];
            r.recommendations = f[3];
            r.date = {1, 1, 2000};
            r.doctorId = 0;
        }
        if (existsPatient(r.patientId) && r.id > 0) {
            records.push_back(r);
        }
    });
    loadLines("data/prescriptions.txt", [&](const auto& f) {
        if (f.size() >= 8) {
            Prescription p;
            p.id = std::stoi(f[0]);
            p.patientId = std::stoi(f[1]);
            p.doctorId = std::stoi(f[2]);
            p.recordId = std::stoi(f[3]);
            p.date = {
                std::stoi(f[4]),
                std::stoi(f[5]),
                std::stoi(f[6])
            };
            p.name = f[7];
            p.dosage = f.size() > 8 ? f[8] : "";
            p.instructions = f.size() > 9 ? f[9] : "";
            if (p.date.isValid() &&
                existsPatient(p.patientId) &&
                existsDoctor(p.doctorId)) {
                prescriptions.push_back(p);
            }
        }
    });
    loadLines("data/payments.txt", [&](const auto& f) {
        if (f.size() >= 6) {
            Payment p;
            p.id = std::stoi(f[0]);
            p.patientId = std::stoi(f[1]);
            p.amount = std::stod(f[2]);
            p.date = {
                std::stoi(f[3]),
                std::stoi(f[4]),
                std::stoi(f[5])
            };
            p.service = f.size() > 6
                ? f[6]
                : "Медицинская услуга";
            if (p.amount > 0 &&
                p.date.isValid() &&
                existsPatient(p.patientId)) {
                payments.push_back(p);
            }
        }
    });
}
void Database::save() const {
    std::filesystem::create_directories("data");
    auto open = [](const std::string& p) {
        std::ofstream f(p);
        if (!f) {
            throw FileException(
                "Не удалось открыть файл для записи: " + p
            );
        }
        return f;
    };
    {
        auto f = open("data/patients.txt");
        for (const auto& p : patients) {
            auto d = p.getBirthDate();
            f << p.getId() << ';'
              << d.day << ';'
              << d.month << ';'
              << d.year << ';'
              << p.getName() << ';'
              << p.getPhone() << ';'
              << p.getEmail() << '\n';
        }
    }
    {
        auto f = open("data/appointments.txt");
        for (const auto& a : appointments) {
            f << a.id << ';'
              << a.patientId << ';'
              << a.doctorId << ';'
              << a.date.day << ';'
              << a.date.month << ';'
              << a.date.year << ';'
              << a.startTime << ';'
              << a.durationMin << ';'
              << statusToString(a.status) << '\n';
        }
    }
    {
        auto f = open("data/records.txt");
        for (const auto& r : records) {
            f << r.id << ';'
              << r.patientId << ';'
              << r.doctorId << ';'
              << r.appointmentId << ';'
              << r.date.day << ';'
              << r.date.month << ';'
              << r.date.year << ';'
              << r.complaints << ';'
              << r.diagnosis << ';'
              << r.recommendations << '\n';
        }
    }
    {
        auto f = open("data/prescriptions.txt");
        for (const auto& p : prescriptions) {
            f << p.id << ';'
              << p.patientId << ';'
              << p.doctorId << ';'
              << p.recordId << ';'
              << p.date.day << ';'
              << p.date.month << ';'
              << p.date.year << ';'
              << p.name << ';'
              << p.dosage << ';'
              << p.instructions << '\n';
        }
    }
    {
        auto f = open("data/payments.txt");
        for (const auto& p : payments) {
            f << p.id << ';'
              << p.patientId << ';'
              << std::fixed << std::setprecision(2)
              << p.amount << ';'
              << p.date.day << ';'
              << p.date.month << ';'
              << p.date.year << ';'
              << p.service << '\n';
        }
    }
}
// ==================== AUTHORIZATION ====================
UserAccount AuthService::login(
    const std::string& l,
    const std::string& p
) {
    if (l == "admin" && p == "admin123") {
        return {l, p, Role::Admin, 0};
    }
    if (l == "doctor" && p == "doc123") {
        return {l, p, Role::Doctor, 1};
    }
    if (l == "registrar" && p == "reg123") {
        return {l, p, Role::Registrar, 0};
    }
    throw AuthException("Неверный логин или пароль");
}
// ==================== PATIENTS ====================
void PatientService::addPatient() {
    auto& d = Database::instance();
    auto n = inputLine("ФИО пациента: ");
    auto birth = inputDate();
    auto ph = inputLine("Телефон: ");
    auto em = inputLine("Email: ");
    if (n.empty() || ph.empty()) {
        throw ValidationException(
            "ФИО и телефон обязательны"
        );
    }
    d.getPatients().emplace_back(
        nextPatientId(d.getPatients()),
        n,
        birth,
        ph,
        em
    );
    d.save();
    std::cout << "Пациент добавлен.\n";
}
void PatientService::showPatients() const {
    const auto& v = Database::instance().getPatients();
    if (v.empty()) {
        std::cout << "Пациенты отсутствуют.\n";
        return;
    }
    for (const auto& p : v) {
        std::cout << p.getId() << ". "
                  << p.getInfo() << '\n';
    }
}
void PatientService::searchPatient() const {
    auto q = inputLine("Введите часть ФИО: ");
    bool found = false;
    for (const auto& p : Database::instance().getPatients()) {
        if (p.getName().find(q) != std::string::npos) {
            std::cout << p.getId() << ". "
                      << p.getInfo() << '\n';
            found = true;
        }
    }
    if (!found) {
        std::cout << "Пациенты не найдены.\n";
    }
}
void PatientService::editPatient() {
    auto& v = Database::instance().getPatients();
    int id = inputInt("ID пациента: ");
    auto it = std::find_if(
        v.begin(), v.end(),
        [&](const Patient& p) {
            return p.getId() == id;
        }
    );
    if (it == v.end()) {
        throw ValidationException("Пациент не найден");
    }
    std::string n = inputLine("Новое ФИО: ");
    std::string ph = inputLine("Новый телефон: ");
    std::string em = inputLine("Новый email: ");
    if (n.empty() || ph.empty()) {
        throw ValidationException(
            "ФИО и телефон обязательны"
        );
    }
    Date b = inputDate();
    Patient replacement(id, n, b, ph, em);
    *it = replacement;
    Database::instance().save();
    std::cout << "Данные пациента изменены.\n";
}
void PatientService::deletePatient() {
    auto& d = Database::instance();
    int id = inputInt("ID пациента: ");
    if (!existsPatient(id)) {
        throw ValidationException("Пациент не найден");
    }
    if (std::any_of(
        d.getAppointments().begin(),
        d.getAppointments().end(),
        [&](const Appointment& a) {
            return a.patientId == id &&
                   a.status == AppointmentStatus::Planned;
        }
    )) {
        throw ValidationException(
            "Нельзя удалить пациента с запланированными приёмами"
        );
    }
    auto& v = d.getPatients();
    v.erase(
        std::remove_if(
            v.begin(), v.end(),
            [&](const Patient& p) {
                return p.getId() == id;
            }
        ),
        v.end()
    );
    d.save();
    std::cout << "Пациент удалён.\n";
}
// ==================== DOCTORS ====================
void DoctorService::showDoctors() const {
    for (const auto& d : Database::instance().getDoctors()) {
        std::cout << d.getId() << ". "
                  << d.getInfo() << '\n';
    }
}
void DoctorService::showSchedule() const {
    auto& db = Database::instance();
    for (const auto& s : db.getSchedules()) {
        auto it = std::find_if(
            db.getDoctors().begin(),
            db.getDoctors().end(),
            [&](const Doctor& d) {
                return d.getId() == s.doctorId;
            }
        );
        if (it != db.getDoctors().end()) {
            std::cout << it->getName()
                      << " (" << it->getSpecialization() << "): "
                      << s.days << ", "
                      << s.startTime << "-"
                      << s.endTime << '\n';
        }
    }
}
// ==================== APPOINTMENTS ====================
void AppointmentService::addAppointment() {
    auto& d = Database::instance();
    DoctorService().showDoctors();
    int did = inputInt("ID врача: ");
    if (!existsDoctor(did)) {
        throw ValidationException("Врач не найден");
    }
    PatientService().showPatients();
    int pid = inputInt("ID пациента: ");
    if (!existsPatient(pid)) {
        throw ValidationException("Пациент не найден");
    }
    Date date = inputDate();
    if (date.weekday() > 4) {
        throw AppointmentException(
            "Запись возможна только с понедельника по пятницу"
        );
    }
    std::string time = inputLine(
        "Время начала (ЧЧ:ММ): "
    );
    if (!validTime(time)) {
        throw ValidationException("Неверный формат времени");
    }
    int duration = inputInt(
        "Продолжительность (минут, 30-180): "
    );
    if (duration < 30 || duration > 180 || duration % 30) {
        throw ValidationException(
            "Продолжительность должна быть от 30 до 180 минут с шагом 30"
        );
    }
    auto s = std::find_if(
        d.getSchedules().begin(),
        d.getSchedules().end(),
        [&](const DoctorSchedule& x) {
            return x.doctorId == did;
        }
    );
    if (s == d.getSchedules().end() ||
        toMinutes(time) < toMinutes(s->startTime) ||
        toMinutes(time) + duration > toMinutes(s->endTime)) {
        throw AppointmentException(
            "Время выходит за рабочее расписание врача"
        );
    }
    int start = toMinutes(time);
    for (const auto& a : d.getAppointments()) {
        if (a.status == AppointmentStatus::Planned &&
            sameDate(a.date, date)) {
            if (a.doctorId == did &&
                overlap(
                    start, duration,
                    toMinutes(a.startTime), a.durationMin
                )) {
                throw AppointmentException(
                    "У врача уже есть приём в это время"
                );
            }
            if (a.patientId == pid &&
                overlap(
                    start, duration,
                    toMinutes(a.startTime), a.durationMin
                )) {
                throw AppointmentException(
                    "У пациента уже есть приём в это время"
                );
            }
        }
    }
    d.getAppointments().push_back({
        nextId(d.getAppointments()),
        pid,
        did,
        date,
        time,
        duration,
        AppointmentStatus::Planned
    });
    d.save();
    std::cout << "Приём записан.\n";
}
void AppointmentService::showAppointments(int doctorId) const {
    auto& d = Database::instance();
    bool any = false;
    for (const auto& a : d.getAppointments()) {
        if (doctorId && a.doctorId != doctorId) {
            continue;
        }
        any = true;
        std::string pn = "?";
        std::string dn = "?";
        for (const auto& p : d.getPatients()) {
            if (p.getId() == a.patientId) {
                pn = p.getName();
            }
        }
        for (const auto& x : d.getDoctors()) {
            if (x.getId() == a.doctorId) {
                dn = x.getName();
            }
        }
        std::cout << "№" << a.id
                  << " | " << a.date.toString()
                  << " " << a.startTime
                  << " (" << a.durationMin << " мин)"
                  << " | " << dn
                  << " | " << pn
                  << " | " << statusToString(a.status)
                  << '\n';
    }
    if (!any) {
        std::cout << "Записей нет.\n";
    }
}
void AppointmentService::showScheduleForDate(int doctorId) const {
    Date date = inputDate();
    if (!date.isValid()) {
        throw ValidationException("Некорректная дата");
    }
    bool found = false;
    for (const auto& a : Database::instance().getAppointments()) {
        if (sameDate(a.date, date) &&
            (!doctorId || a.doctorId == doctorId)) {
            found = true;
            std::cout << a.startTime
                      << " | запись №" << a.id
                      << " | пациент ID " << a.patientId
                      << " | врач ID " << a.doctorId
                      << " | " << statusToString(a.status)
                      << '\n';
        }
    }
    if (!found) {
        std::cout << "На эту дату записей нет.\n";
    }
}
void AppointmentService::cancelAppointment() {
    auto& v = Database::instance().getAppointments();
    int id = inputInt("Номер записи: ");
    auto it = std::find_if(
        v.begin(), v.end(),
        [&](const Appointment& a) {
            return a.id == id;
        }
    );
    if (it == v.end()) {
        throw ValidationException("Запись не найдена");
    }
    if (it->status != AppointmentStatus::Planned) {
        throw AppointmentException(
            "Можно отменить только запланированный приём"
        );
    }
    it->status = AppointmentStatus::Cancelled;
    Database::instance().save();
    std::cout << "Приём отменён.\n";
}
// ==================== MEDICAL RECORDS ====================
void MedicalService::addRecord(int doctorId) {
    auto& d = Database::instance();
    AppointmentService().showAppointments(doctorId);
    int aid = inputInt("Номер завершённого приёма: ");
    auto it = std::find_if(
        d.getAppointments().begin(),
        d.getAppointments().end(),
        [&](const Appointment& a) {
            return a.id == aid &&
                   (!doctorId || a.doctorId == doctorId) &&
                   a.status == AppointmentStatus::Planned;
        }
    );
    if (it == d.getAppointments().end()) {
        throw ValidationException(
            "Запланированный приём не найден"
        );
    }
    MedicalRecord r;
    r.id = nextId(d.getRecords());
    r.patientId = it->patientId;
    r.doctorId = it->doctorId;
    r.appointmentId = it->id;
    r.date = it->date;
    r.complaints = inputLine("Жалобы: ");
    r.diagnosis = inputLine("Диагноз: ");
    r.recommendations = inputLine("Рекомендации: ");
    if (r.diagnosis.empty()) {
        throw ValidationException("Диагноз обязателен");
    }
    d.getRecords().push_back(r);
    it->status = AppointmentStatus::Completed;
    d.save();
    std::cout << "Медицинская запись сохранена.\n";
}
void MedicalService::showRecords(int doctorId) const {
    bool any = false;
    for (const auto& r : Database::instance().getRecords()) {
        if (!doctorId || r.doctorId == doctorId) {
            any = true;
            std::cout << "Запись №" << r.id
                      << " | пациент ID " << r.patientId
                      << " | врач ID " << r.doctorId
                      << " | " << r.date.toString()
                      << "\nЖалобы: " << r.complaints
                      << "\nДиагноз: " << r.diagnosis
                      << "\nРекомендации: " << r.recommendations
                      << "\n";
        }
    }
    if (!any) {
        std::cout << "Медицинских записей нет.\n";
    }
}
// ==================== PRESCRIPTIONS ====================
void MedicalService::addPrescription(int doctorId) {
    auto& d = Database::instance();
    showRecords(doctorId);
    int rid = inputInt("ID медицинской записи: ");
    auto it = std::find_if(
        d.getRecords().begin(),
        d.getRecords().end(),
        [&](const MedicalRecord& r) {
            return r.id == rid &&
                   (!doctorId || r.doctorId == doctorId);
        }
    );
    if (it == d.getRecords().end()) {
        throw ValidationException(
            "Медицинская запись не найдена"
        );
    }
    Prescription p;
    p.id = nextId(d.getPrescriptions());
    p.patientId = it->patientId;
    p.doctorId = it->doctorId;
    p.recordId = rid;
    p.date = it->date;
    p.name = inputLine(
        "Название препарата/процедуры: "
    );
    p.dosage = inputLine("Дозировка: ");
    p.instructions = inputLine("Инструкция: ");
    if (p.name.empty()) {
        throw ValidationException(
            "Название назначения обязательно"
        );
    }
    d.getPrescriptions().push_back(p);
    d.save();
    std::cout << "Назначение сохранено.\n";
}
void MedicalService::showPrescriptions(int doctorId) const {
    bool any = false;
    for (const auto& p : Database::instance().getPrescriptions()) {
        if (!doctorId || p.doctorId == doctorId) {
            any = true;
            std::cout << "№" << p.id
                      << " | пациент ID " << p.patientId
                      << " | " << p.date.toString()
                      << " | " << p.name
                      << " | " << p.dosage
                      << " | " << p.instructions
                      << '\n';
        }
    }
    if (!any) {
        std::cout << "Назначений нет.\n";
    }
}
// ==================== PAYMENTS ====================
void PaymentService::addPayment() {
    auto& d = Database::instance();
    PatientService().showPatients();
    int pid = inputInt("ID пациента: ");
    if (!existsPatient(pid)) {
        throw ValidationException("Пациент не найден");
    }
    std::string service = inputLine(
        "Оплачиваемая услуга: "
    );
    double amount = inputDouble("Сумма: ");
    if (amount <= 0 || amount > 1000000) {
        throw ValidationException(
            "Сумма должна быть больше 0 и не превышать 1000000"
        );
    }
    Date date = inputDate();
    d.getPayments().push_back({
        nextId(d.getPayments()),
        pid,
        amount,
        date,
        service
    });
    d.save();
    std::cout << "Оплата добавлена.\n";
}
void PaymentService::showPayments() const {
    bool any = false;
    for (const auto& p : Database::instance().getPayments()) {
        any = true;
        std::cout << "№" << p.id
                  << " | пациент ID " << p.patientId
                  << " | " << p.service
                  << " | " << std::fixed
                  << std::setprecision(2) << p.amount
                  << " | " << p.date.toString()
                  << '\n';
    }
    if (!any) {
        std::cout << "Оплат нет.\n";
    }
}
// ==================== REPORTS ====================
void ReportService::showSummary() const {
    const auto& d = Database::instance();
    double sum = 0;
    for (const auto& p : d.getPayments()) {
        sum += p.amount;
    }
    std::cout
        << "\n=== СВОДНЫЙ ОТЧЁТ ===\n"
        << "Пациентов: " << d.getPatients().size()
        << "\nВрачей: " << d.getDoctors().size()
        << "\nВсего записей: " << d.getAppointments().size()
        << "\nМедицинских записей: " << d.getRecords().size()
        << "\nНазначений: " << d.getPrescriptions().size()
        << "\nПлатежей: " << d.getPayments().size()
        << "\nСумма платежей: "
        << std::fixed << std::setprecision(2) << sum
        << "\n";
}
// ==================== INPUT ====================
std::string inputLine(const std::string& m) {
    std::cout << m;
    std::string s;
    if (!std::getline(std::cin >> std::ws, s)) {
        throw ClinicException("Ввод прерван");
    }
    return s;
}
int inputInt(const std::string& m) {
    for (;;) {
        auto s = inputLine(m);
        try {
            size_t p = 0;
            int x = std::stoi(s, &p);
            if (p == s.size()) {
                return x;
            }
        }
        catch (...) {}
        std::cout << "Введите целое число.\n";
    }
}
double inputDouble(const std::string& m) {
    for (;;) {
        auto s = inputLine(m);
        try {
            size_t p = 0;
            double x = std::stod(s, &p);
            if (p == s.size() && std::isfinite(x)) {
                return x;
            }
        }
        catch (...) {}
        std::cout << "Введите корректное число.\n";
    }
}
Date inputDate() {
    Date d;
    d.day = inputInt("День: ");
    d.month = inputInt("Месяц: ");
    d.year = inputInt("Год: ");
    if (!d.isValid()) {
        throw ValidationException("Некорректная дата");
    }
    return d;
}
// ==================== ADMIN MENU ====================
void AdminMenu::run() {
    PatientService p;
    DoctorService d;
    AppointmentService a;
    MedicalService m;
    PaymentService pay;
    ReportService rep;
    for (;;) {
        std::cout
            << "\n========== ГЛАВНОЕ МЕНЮ ==========\n"
            << "1. Управление пациентами\n"
            << "2. Врачи и расписание\n"
            << "3. Запись на приём\n"
            << "4. Управление приёмами\n"
            << "5. Медицинские карты\n"
            << "6. Назначения\n"
            << "7. Оплата услуг\n"
            << "8. Отчёты\n"
            << "0. Выход\n"
            << "==================================\n";
        int choice = inputInt("Выберите раздел: ");
        try {
            switch (choice) {
                case 1: {
                    for (;;) {
                        std::cout
                            << "\n--- УПРАВЛЕНИЕ ПАЦИЕНТАМИ ---\n"
                            << "1. Добавить пациента\n"
                            << "2. Показать всех пациентов\n"
                            << "3. Найти пациента\n"
                            << "4. Изменить данные пациента\n"
                            << "5. Удалить пациента\n"
                            << "0. Назад\n";
                        int c = inputInt("Выбор: ");
                        if (c == 0) break;
                        try {
                            switch (c) {
                                case 1: p.addPatient(); break;
                                case 2: p.showPatients(); break;
                                case 3: p.searchPatient(); break;
                                case 4: p.editPatient(); break;
                                case 5: p.deletePatient(); break;
                                default:
                                    std::cout << "Нет такого пункта.\n";
                            }
                        }
                        catch (const std::exception& e) {
                            std::cout << "Ошибка: "
                                      << e.what() << '\n';
                        }
                    }
                    break;
                }
                case 2: {
                    for (;;) {
                        std::cout
                            << "\n--- ВРАЧИ И РАСПИСАНИЕ ---\n"
                            << "1. Список врачей\n"
                            << "2. Рабочее расписание\n"
                            << "0. Назад\n";
                        int c = inputInt("Выбор: ");
                        if (c == 0) break;
                        switch (c) {
                            case 1: d.showDoctors(); break;
                            case 2: d.showSchedule(); break;
                            default:
                                std::cout << "Нет такого пункта.\n";
                        }
                    }
                    break;
                }
                case 3:
                    a.addAppointment();
                    break;
                case 4: {
                    for (;;) {
                        std::cout
                            << "\n--- УПРАВЛЕНИЕ ПРИЁМАМИ ---\n"
                            << "1. Показать все приёмы\n"
                            << "2. Приёмы на определённую дату\n"
                            << "3. Отменить приём\n"
                            << "0. Назад\n";
                        int c = inputInt("Выбор: ");
                        if (c == 0) break;
                        try {
                            switch (c) {
                                case 1: a.showAppointments(); break;
                                case 2: a.showScheduleForDate(); break;
                                case 3: a.cancelAppointment(); break;
                                default:
                                    std::cout << "Нет такого пункта.\n";
                            }
                        }
                        catch (const std::exception& e) {
                            std::cout << "Ошибка: "
                                      << e.what() << '\n';
                        }
                    }
                    break;
                }
                case 5: {
                    for (;;) {
                        std::cout
                            << "\n--- МЕДИЦИНСКИЕ КАРТЫ ---\n"
                            << "1. Создать медицинскую запись\n"
                            << "2. Просмотреть медицинские записи\n"
                            << "0. Назад\n";
                        int c = inputInt("Выбор: ");
                        if (c == 0) break;
                        try {
                            switch (c) {
                                case 1: m.addRecord(); break;
                                case 2: m.showRecords(); break;
                                default:
                                    std::cout << "Нет такого пункта.\n";
                            }
                        }
                        catch (const std::exception& e) {
                            std::cout << "Ошибка: "
                                      << e.what() << '\n';
                        }
                    }
                    break;
                }
                case 6: {
                    for (;;) {
                        std::cout
                            << "\n--- НАЗНАЧЕНИЯ ---\n"
                            << "1. Оформить назначение\n"
                            << "2. Просмотреть назначения\n"
                            << "0. Назад\n";
                        int c = inputInt("Выбор: ");
                        if (c == 0) break;
                        try {
                            switch (c) {
                                case 1: m.addPrescription(); break;
                                case 2: m.showPrescriptions(); break;
                                default:
                                    std::cout << "Нет такого пункта.\n";
                            }
                        }
                        catch (const std::exception& e) {
                            std::cout << "Ошибка: "
                                      << e.what() << '\n';
                        }
                    }
                    break;
                }
                case 7: {
                    for (;;) {
                        std::cout
                            << "\n--- ОПЛАТА УСЛУГ ---\n"
                            << "1. Добавить оплату\n"
                            << "2. Просмотреть оплаты\n"
                            << "0. Назад\n";
                        int c = inputInt("Выбор: ");
                        if (c == 0) break;
                        try {
                            switch (c) {
                                case 1: pay.addPayment(); break;
                                case 2: pay.showPayments(); break;
                                default:
                                    std::cout << "Нет такого пункта.\n";
                            }
                        }
                        catch (const std::exception& e) {
                            std::cout << "Ошибка: "
                                      << e.what() << '\n';
                        }
                    }
                    break;
                }
                case 8:
                    rep.showSummary();
                    break;
                case 0:
                    return;
                default:
                    std::cout << "Нет такого раздела.\n";
            }
        }
        catch (const std::exception& e) {
            std::cout << "Ошибка: " << e.what() << '\n';
        }
    }
}
// ==================== DOCTOR MENU ====================
void DoctorMenu::run() {
    AppointmentService a;
    MedicalService m;
    for (;;) {
        std::cout
            << "\n========== МЕНЮ ВРАЧА ==========\n"
            << "1. Моё расписание\n"
            << "2. Информация о пациентах\n"
            << "3. История медицинских записей\n"
            << "4. Создать медицинскую запись\n"
            << "5. Оформить назначение\n"
            << "6. Мои назначения\n"
            << "0. Выход\n"
            << "================================\n";
        int c = inputInt("Выбор: ");
        try {
            switch (c) {
                case 1:
                    a.showScheduleForDate(doctorId);
                    break;
                case 2:
                    PatientService().showPatients();
                    break;
                case 3:
                    m.showRecords(doctorId);
                    break;
                case 4:
                    m.addRecord(doctorId);
                    break;
                case 5:
                    m.addPrescription(doctorId);
                    break;
                case 6:
                    m.showPrescriptions(doctorId);
                    break;
                case 0:
                    return;
                default:
                    std::cout << "Нет такого пункта.\n";
            }
        }
        catch (const std::exception& e) {
            std::cout << "Ошибка: " << e.what() << '\n';
        }
    }
}
// ==================== REGISTRAR MENU ====================
void RegistrarMenu::run() {
    PatientService p;
    DoctorService d;
    AppointmentService a;
    for (;;) {
        std::cout
            << "\n========== МЕНЮ РЕГИСТРАТОРА ==========\n"
            << "1. Управление пациентами\n"
            << "2. Врачи и расписание\n"
            << "3. Запись на приём\n"
            << "4. Управление приёмами\n"
            << "0. Выход\n"
            << "=======================================\n";
        int choice = inputInt("Выберите раздел: ");
        try {
            switch (choice) {
                case 1: {
                    for (;;) {
                        std::cout
                            << "\n--- ПАЦИЕНТЫ ---\n"
                            << "1. Добавить пациента\n"
                            << "2. Список пациентов\n"
                            << "3. Поиск пациента\n"
                            << "0. Назад\n";
                        int c = inputInt("Выбор: ");
                        if (c == 0) break;
                        try {
                            switch (c) {
                                case 1: p.addPatient(); break;
                                case 2: p.showPatients(); break;
                                case 3: p.searchPatient(); break;
                                default:
                                    std::cout << "Нет такого пункта.\n";
                            }
                        }
                        catch (const std::exception& e) {
                            std::cout << "Ошибка: "
                                      << e.what() << '\n';
                        }
                    }
                    break;
                }
                case 2: {
                    for (;;) {
                        std::cout
                            << "\n--- ВРАЧИ И РАСПИСАНИЕ ---\n"
                            << "1. Список врачей\n"
                            << "2. Рабочее расписание\n"
                            << "0. Назад\n";
                        int c = inputInt("Выбор: ");
                        if (c == 0) break;
                        switch (c) {
                            case 1: d.showDoctors(); break;
                            case 2: d.showSchedule(); break;
                            default:
                                std::cout << "Нет такого пункта.\n";
                        }
                    }
                    break;
                }
                case 3:
                    a.addAppointment();
                    break;
                case 4: {
                    for (;;) {
                        std::cout
                            << "\n--- УПРАВЛЕНИЕ ПРИЁМАМИ ---\n"
                            << "1. Все приёмы\n"
                            << "2. Приёмы на дату\n"
                            << "3. Отменить приём\n"
                            << "0. Назад\n";
                        int c = inputInt("Выбор: ");
                        if (c == 0) break;
                        try {
                            switch (c) {
                                case 1: a.showAppointments(); break;
                                case 2: a.showScheduleForDate(); break;
                                case 3: a.cancelAppointment(); break;
                                default:
                                    std::cout << "Нет такого пункта.\n";
                            }
                        }
                        catch (const std::exception& e) {
                            std::cout << "Ошибка: "
                                      << e.what() << '\n';
                        }
                    }
                    break;
                }
                case 0:
                    return;
                default:
                    std::cout << "Нет такого раздела.\n";
            }
        }
        catch (const std::exception& e) {
            std::cout << "Ошибка: " << e.what() << '\n';
        }
    }
}
// ==================== MENU FACTORY ====================
RoleMenu* MenuFactory::create(const UserAccount& u) {
    switch (u.role) {
        case Role::Admin:
            return new AdminMenu();
        case Role::Doctor:
            return new DoctorMenu(u.doctorId);
        case Role::Registrar:
            return new RegistrarMenu();
    }
    throw ClinicException("Неизвестная роль");
}
}