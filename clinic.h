#ifndef CLINIC_H
#define CLINIC_H

#include "models.h"
#include <vector>
#include <stdexcept>
#include <string>

namespace clinic {

class ClinicException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class FileException : public ClinicException {
public:
    using ClinicException::ClinicException;
};

class ValidationException : public ClinicException {
public:
    using ClinicException::ClinicException;
};

class AuthException : public ClinicException {
public:
    using ClinicException::ClinicException;
};

class AppointmentException : public ClinicException {
public:
    using ClinicException::ClinicException;
};

class Database {
    std::vector<Patient> patients;
    std::vector<Doctor> doctors;
    std::vector<DoctorSchedule> schedules;
    std::vector<Appointment> appointments;
    std::vector<MedicalRecord> records;
    std::vector<Prescription> prescriptions;
    std::vector<Payment> payments;

    Database() = default;

public:
    static Database& instance();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    auto& getPatients() { return patients; }
    const auto& getPatients() const { return patients; }

    auto& getDoctors() { return doctors; }
    const auto& getDoctors() const { return doctors; }

    auto& getSchedules() { return schedules; }
    const auto& getSchedules() const { return schedules; }

    auto& getAppointments() { return appointments; }
    const auto& getAppointments() const { return appointments; }

    auto& getRecords() { return records; }
    const auto& getRecords() const { return records; }

    auto& getPrescriptions() { return prescriptions; }
    const auto& getPrescriptions() const { return prescriptions; }

    auto& getPayments() { return payments; }
    const auto& getPayments() const { return payments; }

    void load();
    void save() const;
};

class AuthService {
public:
    UserAccount login(const std::string&, const std::string&);
};

class PatientService {
public:
    void addPatient();
    void showPatients() const;
    void searchPatient() const;
    void editPatient();
    void deletePatient();
};

class DoctorService {
public:
    void showDoctors() const;
    void showSchedule() const;
};

class AppointmentService {
public:
    void addAppointment();
    void showAppointments(int doctorId = 0) const;
    void showScheduleForDate(int doctorId = 0) const;
    void cancelAppointment();
};

class MedicalService {
public:
    void addRecord(int doctorId = 0);
    void showRecords(int doctorId = 0) const;
    void addPrescription(int doctorId = 0);
    void showPrescriptions(int doctorId = 0) const;
};

class PaymentService {
public:
    void addPayment();
    void showPayments() const;
};

class ReportService {
public:
    void showSummary() const;
};

class RoleMenu {
public:
    virtual void run() = 0;
    virtual ~RoleMenu() = default;
};

class AdminMenu : public RoleMenu {
public:
    void run() override;
};

class DoctorMenu : public RoleMenu {
    int doctorId;

public:
    explicit DoctorMenu(int id = 0) : doctorId(id) {}
    void run() override;
};

class RegistrarMenu : public RoleMenu {
public:
    void run() override;
};

class MenuFactory {
public:
    static RoleMenu* create(const UserAccount&);
};

std::string inputLine(const std::string&);
int inputInt(const std::string&);
double inputDouble(const std::string&);
Date inputDate();

}

#endif