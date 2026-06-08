#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <chrono>
#include <thread>

using namespace std;

struct LokerWriteModel {
    string lowonganId;
    string judul;
    string deskripsi;
    string kategori;
    string kontak;
    string deadline;
    string statusKetersediaan;
};

struct LokerReadDto {
    string lowonganId;
    string judul;
    string kategori;
    string deadline;
    bool isUrgent;          
};

class SepuluhPeluangDatabase {
public:
    unordered_map<string, LokerWriteModel> writeStorage;
    unordered_map<string, LokerReadDto> readStorage;
};

SepuluhPeluangDatabase appDatabase;

// Objek Data Perintah untuk membuat postingan baru
struct CreateLokerCommand {
    string id;
    string judul;
    string deskripsi;
    string kategori;
    string kontak;
    string deadline;
    int tahunBerjalan;
};

class LokerCommandHandler {
public:
    void handle(CreateLokerCommand command) {
        cout << "[COMMAND] Menerima perintah pembuatan lowongan: '" << command.judul << "'" << endl;

        int tahunDeadline = stoi(command.deadline.substr(0, 4));
        if (tahunDeadline < command.tahunBerjalan) {
            cout << "[COMMAND ERROR] Validasi Gagal: Tanggal deadline '" << command.deadline 
                 << "' sudah kedaluwarsa dari tahun berjalan (" << command.tahunBerjalan << ")!\n" << endl;
            return;
        }
        this_thread::sleep_for(chrono::milliseconds(200)); 

        LokerWriteModel dataAsli = {
            command.id,
            command.judul,
            command.deskripsi,
            command.kategori,
            command.kontak,
            command.deadline,
            "Aktif"
        };
        
        appDatabase.writeStorage[command.id] = dataAsli;
        cout << "[COMMAND SUCCESS] Data asli berhasil disimpan dengan aman di Write Storage." << endl;

        projectToReadStorage(dataAsli, command.tahunBerjalan);
    }

private:
    // Fungsi Proyektor: Mengubah data transaksi menjadi data siap saji di sisi baca
    void projectToReadStorage(LokerWriteModel data, int tahunBerjalan) {
        LokerReadDto readDto;
        readDto.lowonganId = data.lowonganId;
        readDto.judul = data.judul;
        readDto.kategori = data.kategori;
        readDto.deadline = data.deadline;
        
        int tahunDeadline = stoi(data.deadline.substr(0, 4));
        readDto.isUrgent = (tahunDeadline == tahunBerjalan);

        appDatabase.readStorage[data.lowonganId] = readDto;
        cout << "[SINKRONISASI EVENT] Proyeksi DTO selesai. Data siap saji masuk ke Read Storage.\n" << endl;
    }
};

struct GetVacanciesQuery {
    string kataKunci;
    string filterKategori;
};

class LokerQueryHandler {
public:
    vector<LokerReadDto> handle(GetVacanciesQuery query) {
        cout << "[QUERY] Mahasiswa mengeksekusi pencarian pintar..." << endl;
        vector<LokerReadDto> hasilPencarian;

        string keywordLower = query.kataKunci;
        transform(keywordLower.begin(), keywordLower.end(), keywordLower.begin(), ::tolower);

        for (const auto& pair : appDatabase.readStorage) {
            LokerReadDto dto = pair.second;

            string judulLower = dto.judul;
            transform(judulLower.begin(), judulLower.end(), judulLower.begin(), ::tolower);

            bool cocokKataKunci = query.kataKunci.empty() || (judulLower.find(keywordLower) != string::npos);
            bool cocokKategori = query.filterKategori.empty() || (dto.kategori == query.filterKategori);

            if (cocokKataKunci && cocokKategori) {
                hasilPencarian.push_back(dto);
            }
        }
        return hasilPencarian;
    }
};

int main() {
    int TAHUN_SISTEM_BERJALAN = 2026;
    LokerCommandHandler commandHandler;
    LokerQueryHandler queryHandler;

    cout << "===============================================================" << endl;
    cout << "      PROTOTYPE IMPLEMENTASI CQRS - SEPULUH PELUANG  " << endl;
    cout << "===============================================================\n" << endl;

    cout << "Case Command - Success" << endl;
    CreateLokerCommand cmd1 = {
        "JOB-001",
        "Riset Pengolahan Citra Digital Lab Informatika",
        "Dicari mahasiswa semester 6 untuk membantu proyek riset deteksi penyakit tanaman...",
        "Riset",
        "08123456789 (Dr. Sarwosri)",
        "2026-11-30",
        TAHUN_SISTEM_BERJALAN
    };
    commandHandler.handle(cmd1);

    cout << "Case Command - Invalid" << endl;
    CreateLokerCommand cmd2 = {
        "JOB-002",
        "Magang Fullstack Developer di Startup Alumni",
        "Dibutuhkan keahlian React dan Node.js...",
        "Magang",
        "alumni@alumni.its.ac.id",
        "2025-05-01",
        TAHUN_SISTEM_BERJALAN
    };
    commandHandler.handle(cmd2);

    cout << "Case Query" << endl;
    GetVacanciesQuery kueriMahasiswa = {"riset", "Riset"};
    vector<LokerReadDto> hasil = queryHandler.handle(kueriMahasiswa);

    // Pemaparan Hasil Kueri ke UI Layar Mahasiswa
    cout << "Menampilkan Hasil Query:" << endl;
    if (hasil.empty()) {
        cout << "Tidak ada lowongan yang cocok." << endl;
    } else {
        for (const auto& lowongan : hasil) {
            cout << "  > [" << lowongan.lowonganId << "] " << lowongan.judul << endl;
            cout << "    Kategori : " << lowongan.kategori << endl;
            cout << "    Deadline : " << lowongan.deadline << endl;
            cout << "    Status   : " << (lowongan.isUrgent ? "URGENT (Batas Waktu Tahun Ini!)" : "Normal") << endl;
        }
    }
    cout << "\n===============================================================" << endl;

    return 0;
}