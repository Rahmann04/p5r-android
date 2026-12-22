package io.github.p5rrecomp;

import java.util.HashMap;
import java.util.Locale;
import java.util.Map;

/**
 * Indonesian launcher-only translations for the 52 Thieves Den awards.
 * Keys use the English award names extracted from the user's game data.
 */
final class AchievementTranslations {
    private static final Map<String, String[]> AWARDS = new HashMap<>();

    static {
        add("Supersize My Stomach", "Tantangan Perut Raksasa", "Selesaikan tantangan Big Bang Burger hingga tingkat tertinggi.");
        add("Golden Fingers", "Jari Emas", "Selesaikan seluruh 7 permainan retro.");
        add("Word Wizard", "Ahli Teka-Teki", "Selesaikan 15 teka-teki silang di Leblanc.");
        add("Home Run King", "Raja Home Run", "Pukul 30 home run di tempat latihan bisbol.");
        add("Honorary Bather of Yongen", "Pengunjung Pemandian Yongen", "Kunjungi pemandian Fuji no Yu di Yongen-Jaya sebanyak 15 kali.");
        add("Secondhand Salesman", "Pedagang Barang Bekas", "Kumpulkan 1.000 poin dengan menjual perlengkapan di toko pakaian bekas Kichijoji.");
        add("Working Student", "Pelajar Pekerja", "Lakukan pekerjaan paruh waktu sebanyak 15 kali.");
        add("The Second Boss of Leblanc", "Bos Kedua Leblanc", "Kuasai pembuatan kopi dan kari di Leblanc hingga mendapat pengakuan Sojiro.");
        add("Legend of the Dragon Fist", "Legenda Tinju Naga", "Maksimalkan latihan di pusat kebugaran Shibuya.");
        add("World-Class Launderer", "Ahli Binatu Kelas Dunia", "Cuci 10 jenis perlengkapan kotor yang berbeda di tempat laundry Yongen-Jaya.");
        add("A Master Loves His Maids", "Pelanggan Setia Kafe Maid", "Kunjungi kafe maid di Akihabara sebanyak 4 kali.");
        add("Angler", "Pemancing Andal", "Kumpulkan 100.000 poin dengan memancing di kolam Ichigaya.");
        add("Bookworm", "Kutu Buku", "Selesaikan membaca 40 jenis buku yang berbeda.");
        add("ARCADE Addict", "Pecandu ARCADE", "Menangkan hadiah mesin capit di arcade Akihabara sebanyak 5 kali.");
        add("Phantom Thief Grand Union", "Persatuan Agung Pencuri Hantu", "Maksimalkan hubungan dengan seluruh 23 Confidant.");
        add("Ladies' Man", "Penakluk Hati", "Jalani rute romantis hingga peringkat 10 dengan seluruh 10 Confidant yang dapat menjadi pasangan.");
        add("Ladies’ Man", "Penakluk Hati", "Jalani rute romantis hingga peringkat 10 dengan seluruh 10 Confidant yang dapat menjadi pasangan.");
        add("We Stand as Equals", "Kita Setara", "Jalani rute persahabatan hingga peringkat 10 dengan seluruh 10 Confidant yang dapat menjadi pasangan.");
        add("We Stand As Equals", "Kita Setara", "Jalani rute persahabatan hingga peringkat 10 dengan seluruh 10 Confidant yang dapat menjadi pasangan.");
        add("Benefactor", "Dermawan", "Berikan total 10 hadiah kepada seorang Confidant.");
        add("Devotion to the Arts", "Dedikasi pada Seni", "Minta Yusuke menggandakan 10 kartu kemampuan.");
        add("Spirited Dartsman", "Pemain Dart Bersemangat", "Mainkan dart di Kichijoji sebanyak 10 kali.");
        add("Pool Shark Pup", "Jagoan Biliar", "Mainkan biliar di Kichijoji sebanyak 5 kali.");
        add("Jazz Cat", "Pecinta Jazz", "Kunjungi Jazz Jin sebanyak 7 kali.");
        add("Sick With Spending", "Hobi Berbelanja", "Belanjakan setidaknya 500.000 yen di klinik medis Takemi.");
        add("Military Millionaire", "Jutawan Militer", "Belanjakan setidaknya 1.000.000 yen di toko airsoft Iwai.");
        add("Custom Gunman", "Ahli Modifikasi Senjata", "Modifikasi 20 senjata dengan nama yang berbeda di toko airsoft Iwai.");
        add("Catcher in the Roof Garden", "Pemanen Kebun Atap", "Panen sayuran dari kebun atap sekolah milik Haru sebanyak 5 kali.");
        add("Exemplary Teamwork", "Kerja Sama Tim Teladan", "Lakukan 50 serangan All-Out.");
        add("Negotiator", "Negosiator", "Rekrut 30 Persona melalui negosiasi yang berhasil.");
        add("Lethal Gunman", "Penembak Mematikan", "Lakukan Down Shot sebanyak 30 kali.");
        add("The Shadow Diplomat", "Diplomat Bayangan", "Lakukan negosiasi dengan Shadow sebanyak 100 kali.");
        add("Crack Shot", "Penembak Jitu", "Kalahkan 100 musuh menggunakan senjata api.");
        add("Bombers", "Pengebom", "Kalahkan 100 musuh menggunakan ledakan Shadow Bencana.");
        add("The Phantom Bombers", "Pengebom Phantom", "Kalahkan 100 musuh menggunakan ledakan Shadow Bencana.");
        add("Master Technician", "Teknisi Ulung", "Berikan serangan Teknis sebanyak 100 kali.");
        add("Ultimate Attack", "Serangan Pamungkas", "Berikan kerusakan minimal 9.999 dalam satu serangan tanpa menggunakan All-Out Attack.");
        add("Lucky Star", "Bintang Keberuntungan", "Lakukan penyergapan terhadap 30 Demon Harta Karun.");
        add("The True Reaper", "Sang Penuai Sejati", "Kalahkan Reaper setidaknya 5 kali.");
        add("Senpai in Life", "Senpai dalam Kehidupan", "Kalahkan Jose.");
        add("Future Rehabilitation", "Rehabilitasi Masa Depan", "Kalahkan Caroline dan Justine.");
        add("True Rehabilitation", "Rehabilitasi Sejati", "Kalahkan Lavenza.");
        add("Mission Complete", "Misi Selesai", "Selesaikan seluruh permintaan di Mementos.");
        add("Mask Collector", "Kolektor Topeng", "Lengkapi Persona Compendium.");
        add("A Sublime Mask", "Topeng yang Agung", "Naikkan level salah satu Persona Joker hingga level 99.");
        add("All Powerful", "Mahakuasa", "Maksimalkan seluruh statistik salah satu Persona Joker hingga level 99.");
        add("Unlimited Power", "Kekuatan Tanpa Batas", "Maksimalkan seluruh statistik salah satu Persona Joker hingga level 99.");
        add("Professional Killer", "Pembunuh Profesional", "Lakukan penyergapan menggunakan Grappling Hook sebanyak 30 kali.");
        add("In Shadows Unseen", "Tak Terlihat dalam Bayangan", "Lakukan penyergapan terhadap Shadow sebanyak 50 kali.");
        add("The Bold Executioner", "Eksekutor Pemberani", "Lakukan fusi Persona sebanyak 20 kali saat Fusion Alarm aktif.");
        add("Electric Chair Fanatic", "Penggemar Kursi Listrik", "Dapatkan 10 jenis item berbeda melalui kursi listrik.");
        add("Flowers for a Certain Boy", "Bunga untuk Seorang Anak", "Kumpulkan 1.000 bunga di Mementos untuk Jose.");
        add("Stamp by Me", "Stempel Kenanganku", "Dapatkan 150 stempel Mementos dari Jose.");
        add("Lockpicking Expert", "Ahli Membuka Kunci", "Buka 40 peti harta karun yang terkunci.");
        add("A Thief at Heart", "Pencuri Sejati", "Kumpulkan 150 item dengan memeriksa objek di dalam Istana.");
        add("Disappearing Act", "Aksi Menghilang", "Gunakan Smokescreen atau Hypno Mist untuk kabur dari Shadow setelah ketahuan.");

        // Alternate English names used by some regional releases and award references.
        add("Black Hole Belly", "Tantangan Perut Raksasa", "Selesaikan tantangan Big Bang Burger hingga tingkat tertinggi.");
        add("Professor Crossword", "Ahli Teka-Teki", "Selesaikan 15 teka-teki silang di Leblanc.");
        add("Bathhouse Regular", "Pengunjung Pemandian Yongen", "Kunjungi pemandian Fuji no Yu di Yongen-Jaya sebanyak 15 kali.");
        add("Phantom Clothes Seller", "Pedagang Barang Bekas", "Kumpulkan 1.000 poin dengan menjual perlengkapan di toko pakaian bekas Kichijoji.");
        add("Kung Fu Master", "Legenda Tinju Naga", "Maksimalkan latihan di pusat kebugaran Shibuya.");
        add("Charismatic Laundry", "Ahli Binatu Kelas Dunia", "Cuci 10 jenis perlengkapan kotor yang berbeda di tempat laundry Yongen-Jaya.");
        add("Maid-loving Master", "Pelanggan Setia Kafe Maid", "Kunjungi kafe maid di Akihabara sebanyak 4 kali.");
        add("WE LOVE THE ARCADE", "Pecandu ARCADE", "Menangkan hadiah mesin capit di arcade Akihabara sebanyak 5 kali.");
        add("Countless Masks", "Negosiator", "Rekrut 30 Persona melalui negosiasi yang berhasil.");
        add("Deadly Gunner", "Penembak Mematikan", "Lakukan Down Shot sebanyak 30 kali.");
        add("Expert Negotiator", "Diplomat Bayangan", "Lakukan negosiasi dengan Shadow sebanyak 100 kali.");
        add("Shooting Master", "Penembak Jitu", "Kalahkan 100 musuh menggunakan senjata api.");
        add("Phantom Bombardment", "Pengebom Phantom", "Kalahkan 100 musuh menggunakan ledakan Shadow Bencana.");
        add("The Reaper is Reaped", "Sang Penuai Sejati", "Kalahkan Reaper setidaknya 5 kali.");
        add("Senior in Life", "Senpai dalam Kehidupan", "Kalahkan Jose.");
        add("Beyond Rehabilitation", "Rehabilitasi Masa Depan", "Kalahkan Caroline dan Justine.");
        add("Sublime Mask", "Topeng yang Agung", "Naikkan level salah satu Persona Joker hingga level 99.");
        add("Silent Killer", "Pembunuh Profesional", "Lakukan penyergapan menggunakan Grappling Hook sebanyak 30 kali.");
        add("The Sneaking One", "Tak Terlihat dalam Bayangan", "Lakukan penyergapan terhadap Shadow sebanyak 50 kali.");
        add("Fearless Executioner", "Eksekutor Pemberani", "Lakukan fusi Persona sebanyak 20 kali saat Fusion Alarm aktif.");
        add("Electric Mania", "Penggemar Kursi Listrik", "Dapatkan 10 jenis item berbeda melalui kursi listrik.");
        add("Boys over Flowers", "Bunga untuk Seorang Anak", "Kumpulkan 1.000 bunga di Mementos untuk Jose.");
        add("Expert Lockpicker", "Ahli Membuka Kunci", "Buka 40 peti harta karun yang terkunci.");
        add("Aggressive Searcher", "Pencuri Sejati", "Kumpulkan 150 item dengan memeriksa objek di dalam Istana.");
        add("Escape Artist", "Aksi Menghilang", "Gunakan Smokescreen atau Hypno Mist untuk kabur dari Shadow setelah ketahuan.");
    }

    private static void add(String english, String indonesian, String description) {
        AWARDS.put(key(english), new String[] {indonesian, description});
    }

    private static String key(String value) {
        return value == null ? "" : value.trim().toLowerCase(Locale.ROOT)
                .replace('\u2019', '\'').replaceAll("\\s+", " ");
    }

    static String name(String english) {
        String[] pair = AWARDS.get(key(english));
        return pair != null ? pair[0] : english;
    }

    static String description(String englishName, String fallback) {
        String[] pair = AWARDS.get(key(englishName));
        return pair != null ? pair[1] : fallback;
    }

    private AchievementTranslations() {}
}
