
---- GRUP ----

>> Grup üyelerinizin isimlerini ve e-posta adreslerini doldurun.

2021280005 Settar Berat ALBAYRAK settarberat.albayrak@ogr.deu.edu.tr
2023280130 Enes TOPRAK enes.toprak@ogr.deu.edu.tr

---- AÇIKLAMA ----
>> Pintos dokümantasyonu, ders kitabı, ders notları dışında
>> başvurduğunu ve ders personeliz offline veya online kaynakları belirtin.

- Stanford CS140 Pintos resmi yönergesi
- Operating System Concepts (10. baskı), Silberschatz vd.

                ARGÜMAN VERME
               ================

---- VERİ YAPILARI ----

>> A1: Her yeni veya değiştirilen `struct' ya da `struct' üyesi, global veya statik değişken, `typedef' ya da
>> enumerasyonun bildirimini buraya yapın. Her birinin amacını 25 kelimeyle açıklayın.

Argüman aktarımı için yeni bir global değişken veya struct üyesi eklenmemiştir; işlem tamamen lokal değişkenler ve stack manipülasyonu ile çözülmüştür.

---- ALGORİTMALAR ----

>> A2: Argüman ayrıştırmayı nasıl gerçekleştirdiğinizi kısaca açıklayın. 
>> argv[] elemanlarının doğru sırada olmalarını nasıl sağlıyorsunuz?
>> Yığın sayfasının taşmasını nasıl engelliyorsunuz?

Argüman ayrıştırma setup_stack() fonksiyonu içinde yapılır.
Komut satırı kopyalanır ve strtok_r() ile boşluklardan tokenize
edilir. Tokenler args[] dizisinde tutulur, argc sayılır.

argv[] elemanlarının doğru sırası, pointerleri sondan başa
push ederek sağlanır — en son eklenen en düşük adreste olur,
dolayısıyla argv[0] en küçük adreste, argv[argc-1] en büyükte
yer alır.
Argüman sayısı 64 ile, her argüman
palloc_get_page() ile alınan tek sayfada (4 KB) tutulur.
Bu sınırlar dahilinde stack sayfasının taşması engellenir.

---- GEREKÇE ----

>> A3: Pintos neden strtok_r() fonksiyonunu implement ederken strtok() fonksiyonunu implement etmemiştir?

strtok() global bir durum değişkeni kullanır. Bu, çok iş
parçacıklı ortamlarda farklı thread'lerin aynı durumu
bozabileceği anlamına gelir. strtok_r() ise durumu çağıranın
sağladığı save_ptr değişkeninde tutar.

>> A4: Pintos'ta, çekirdek komutları çalıştırılabilir bir ad ve argümanlar olarak ayırır. Unix benzeri sistemlerde, kabuk bu ayrımı yapar.
>> Unix yaklaşımının en az iki avantajını belirtin.

Güvenlik ve Kararlılık: Dize işleme  işlemleri, bellek taşmaları veya hatalı bellek yönetimlerine oldukça açıktır. Kabukta meydana gelecek bir çökme sadece o kabuk oturumunu etkilerken, çekirdekte yaşanacak bir dize işleme hatası tüm sistemin çökmesine (kernel panic) neden olabilir.
Hız: Çekirdek, sadece en kritik görevleri  en hızlı şekilde yapmak üzere tasarlanmıştır. Argüman ayırma gibi "kullanıcı seviyesindeki" bir iş yükünü kabuğa devrederek kendi performansını arttırır.

                 SİSTEM ÇAĞRILARI
                 ============

---- VERİ YAPILARI ----

>> B1: Her yeni veya değiştirilen `struct' ya da `struct' üyesi, global veya statik değişken, `typedef' ya da
>> enumerasyonun bildirimini buraya yapın. Her birinin amacını 25 kelimeyle açıklayın.

threads/thread.h — struct thread içine eklendi (#ifdef USERPROG)

int exit_status;
 Sürecin çıkış durumu. Varsayılan -1, exit() ile ayarlanır. 
struct semaphore exit_sema;
Child çıkınca parent'ı uyandırmak için kullanılan semafor.
struct semaphore load_sema;
exec() sırasında child'ın load sonucunu parent'a bildirmek için.
struct semaphore wait_sema;
Parent exit_status'u okuyunca child'a devam etmesini söyler.
bool load_success;
Child'ın load işleminin başarılı olup olmadığını tutar.
struct list children;
Thread'in child thread'lerinin listesi.
struct list_elem child_elem;
Parent'ın children listesine bağlanmak için düğüm.
struct file *fd_table[32];
Açık dosya tanımlayıcıları tablosu; fd 2-31 arası kullanılır.
int next_fd;
Bir sonraki atanacak dosya tanımlayıcı numarası (2'den başlar).
struct file *executable;
Çalıştırılabilir dosya. yazma engeli için açık tutulur.
tid_t parent_tid;
Parent thread'in TID değeri.

userprog/syscall.c
static struct lock filesys_lock;
Dosya sistemi erişimlerini seri hale getiren global kilit.

>> B2: Dosya tanımlayıcılarının açık dosyalarla nasıl ilişkilendirildiğini açıklayın.
>> Dosya tanımlayıcıları tüm işletim sistemi genelinde mi yoksa yalnızca tek bir işlemde mi benzersizdir?

Her thread kendi fd_table[32] dizisine sahiptir. fd_table[fd],
o fd'ye karşılık gelen struct file* pointer'ını tutar. fd=0
(stdin) ve fd=1 (stdout) ayrılmıştır; kullanıcı dosyaları
fd=2'den başlar. next_fd her yeni open() çağrısında artırılır.

Dosya tanımlayıcıları yalnızca tek bir süreç içinde benzersizdir.
Farklı süreçler aynı fd numarasını kullanabilir.  Bunlar farklı
struct file* nesnelerine işaret eder. Child süreçler fd'leri
miras almaz.

---- ALGORİTMALAR ----

>> B3: Çekirdekten kullanıcı verilerini okuma ve yazma kodunuzu açıklayın.
Kullanıcı bellekten okuma/yazma validate_ptr() ile korunur:
Sistem çağrısı numarası ve argümanlar get_arg() ile okunur;
her 4-byte okuma hem başlangıç hem bitiş adresini kontrol eder.
String argümanlar validate_str(), buffer argümanlar
validate_buf() ile her byte tek tek doğrulanır.
Geçersiz erişimde süreç -1 çıkış koduyla sonlandırılır.


>> B4: Bir sistem çağrısı, kullanıcı alanından çekirdeğe 4,096 baytlık bir veriyi kopyalıyorsa, 
>> bu sayfa tablosunun (örneğin pagedir_get_page() çağrıları) en az ve en fazla kaç kere denetlenmesi gerektiğini açıklayın.
>> Peki, yalnızca 2 baytlık veriyi kopyalayan bir sistem çağrısı için nasıl bir durum olur? Bu sayılar üzerinde iyileştirme yapılabilir mi?

4096 baytlık veri kopyası için:
- En az: 1 kontrol (veri tek sayfaya sığıyorsa)
- En fazla: 4097 kontrol (her byte ayrı sayfada olabilirse)
  Pratikte: veri iki sayfaya yayılıyorsa 2 kontrol yeterli.

2 baytlık veri kopyası için:
- En az: 1 kontrol (aynı sayfada)
- En fazla: 2 kontrol (sayfa sınırında bölünmüşse)

İyileştirme: Her byte yerine sayfa bazlı kontrol yapılabilir.
Yalnızca başlangıç ve bitiş adresleri kontrol edilerek
performans artırılabilir — ancak bu, sayfa hatasından kurtarma
mekanizması gerektirdiğinden proje 3'te daha uygundur.

>> B5: "wait" sistem çağrısının implementasyonunu kısaca açıklayın ve işlem sonlandırma ile nasıl etkileşime girdiğini belirtin.

process_wait(child_tid):

  1. Mevcut thread'in children listesinde child_tid'li thread
     aranır.
  2. Bulunamazsa (geçersiz TID veya zaten beklenmiş) -1 döner.
  3. Bulunursa sema_down(&child->exit_sema) ile child'ın
     bitmesi beklenir.
  4. Child exit_status okunur, children listesinden çıkarılır.
  5. sema_up(&child->wait_sema) ile child'a devam etmesi
     söylenir.
  6. exit_status döndürülür.

process_exit():
  1. Çıkış mesajı yazdırılır.
  2. Executable dosyası kapatılır (deny_write kaldırılır).
  3. Tüm açık fd'ler kapatılır.
  4. Sayfa dizini yok edilir.
  5. sema_up(&exit_sema) ile parent uyandırılır.
  6. sema_down(&wait_sema) ile parent'ın okuması beklenir.
>> B6: Kullanıcı tarafından belirtilen bir adreste kullanıcı programı belleğine yapılacak her erişim, kötü bir işaretçi değeri nedeniyle başarısız olabilir.
>> Bu tür erişimlerin işlem sonlandırılmasına yol açması gerekir. Sistem çağrıları bu tür erişimlerle doludur, örneğin "write" sistem çağrısı,
>> sistem çağrısı numarasını kullanıcı yığından okumayı, ardından çağrının üç argümanını, sonrasında ise her türlü kullanıcı belleğini okumayı gerektirir
>> ve bunların herhangi biri herhangi bir noktada başarısız olabilir. Bu, tasarım ve hata yönetimi sorunu oluşturur: hata yönetiminin
>> kodun asıl işlevini gölgelemesini nasıl engellersiniz? Ayrıca, bir hata tespit edildiğinde, geçici olarak tahsis edilen tüm kaynakların
>> (kilitler, tamponlar vb.) serbest bırakılmasını nasıl sağlarsınız? Birkaç paragrafta, bu sorunları yönetmek için benimsediğiniz stratejiyi açıklayın.
>> Bir örnek verin.

Tüm kullanıcı pointer'ları, çekirdek bunlara erişmeden önce
validate_ptr(), validate_str() veya validate_buf() ile
doğrulanır. Geçersiz pointer tespit edildiğinde thread_exit()
çağrılır. Bu da process_exit()'i tetikler ve tüm kaynakları
(fd'ler, executable, sayfa dizini) otomatik olarak serbest
bırakır.
Örnek — write sistem çağrısı:
  1. esp doğrulanır (4 byte)
  2. Syscall numarası okunur
  3. fd, buffer, size argümanları get_arg() ile okunur
     (her biri 4-byte kontrol)
  4. validate_buf(buffer, size) ile buffer tüm length boyunca
     kontrol edilir
  5. filesys_lock alınır, file_write() çağrılır, lock bırakılır
Herhangi bir adımda hata olursa thread_exit() çağrılır.
process_exit() içinde filesys_lock alınmamış olduğundan
deadlock riski yoktur. fd_table ve executable otomatik
temizlenir.

---- SENKRONİZASYON ----

>> B7: "exec" sistem çağrısı, yeni çalıştırılabilir dosya yüklenirse -1 döner, bu nedenle yeni çalıştırılabilir dosya yüklenmeden önce dönemez.
>> Kodunuz bunun nasıl sağlandığını nasıl garanti eder? Yükleme başarı/durum bilgisini "exec" çağrısını yapan işleme nasıl iletirsiniz?

exec() sistem çağrısında:
  1. process_execute() çağrılır. Yeni thread oluşturulur.
  2. Parent, sema_down(&child->load_sema) ile bekler.
  3. Child, start_process() içinde load() tamamlandıktan sonra
     load_success alanını ayarlar ve sema_up(&load_sema) yapar.
  4. Parent uyanır. child->load_success'e bakarak başarı
     durumunu öğrenir, -1 veya tid döndürür.

Bu mekanizma sayesinde exec() load tamamlanmadan dönmez.
load_success boolean alanı ve load_sema semaforu, yarış
durumu olmaksızın bilgiyi sağlar.

>> B8: P ana işlemi ile C çocuk işlemi düşünün. P, C çıkmadan önce wait(C) çağırırken doğru senkronizasyonu ve yarış durumlarını nasıl engellersiniz?
>> C çıktıktan sonra nasıl? Her iki durumda da tüm kaynakların serbest bırakılmasını nasıl sağlarsınız? P, beklemeden C çıkmadan önce yada 
>> C çıktıktan sonra terminasyon yaparsa ne olur? Özel durumlar var mı?

P, C çıkmadan wait(C) çağırırsa:
  - P, sema_down(&C->exit_sema) ile bloke olur.
  - C çıkınca process_exit() içinde sema_up(&C->exit_sema)
    yapar, P uyanır, exit_status okur.
  - P, sema_up(&C->wait_sema) yaparak C'nin devam etmesini
    sağlar, C bellekten silinir.

P, C çıktıktan sonra wait(C) çağırırsa:
  - C zaten sema_up(&C->exit_sema) yapmış ve
    sema_down(&C->wait_sema) ile bekliyor.
  - P, sema_down(&C->exit_sema) çağırınca hemen devam eder.
  - exit_status okunur, sema_up(&C->wait_sema) yapılır.

P, wait çağırmadan önce sonlanırsa:
  - P'nin process_exit()'i children listesini temizlemez.
  - C hâlâ sema_down(&C->wait_sema) bekler.
  - Bu durum kaynak sızıntısına yol açabilir. tam çözüm için
    orphan child yönetimi gerekir. Bizim yaptığımız proje bu yöntemi desteklemez.
    Biraz daha üzerinde çalışacak zaman olsaydı ekleyebilirdik.

---- GEREKÇE ----

>> B9: Kullanıcı belleğine çekirdekten erişimi, seçtiğiniz şekilde implement etmenizin nedeni nedir?

Pointer doğrulama için "erişmeden önce doğrula" yöntemi
seçildi (ödev yönergesinde belirtilen ilk yöntem). Her pointer
is_user_vaddr() ve pagedir_get_page() ile kontrol edilir.

Alternatif yöntem (page fault handler'da yakalama) gibi yöntemleride araştırdık. Bunlar daha hızlı
olabilir ancak daha karmaşık hata ayıklamai error recovery gerektirir.

>> B10: Dosya tanımlayıcıları tasarımınızın avantajlarını veya dezavantajlarını nasıl görüyorsunuz?
fd_table[32] dizisi:

Avantajlar:
  - O(1) erişim.
  - Basit implementasyon. Bağıl liste gerektirmez.
  - Her thread bağımsız. Global kilit gerekmez.

Dezavantajlar:
  - Maksimum 30 açık dosya (fd 2-31). bazı uygulamalar için yetersiz olabilir.
  - Kullanılmayan slotlar bellekte yer kaplar.
  - next_fd hiçbir zaman azalmaz. kapatılan fd'ler yeniden kullanılmaz.
>> B11: Varsayılan tid_t'den pid_t'ye yapılan eşleme kimlik eşlemesidir.
>> Eğer bunu değiştirdiyseniz, yaklaşımınızın avantajları nelerdir?

tid_t ve pid_t arasında kimlik eşlemesi kullanıldı,farklı bir yöntem kullanmadık.
Her kullanıcı süreci tek bir kernel thread'e karşılık gelir.
tid ile pid aynı değeri taşır. Ayrı eşleme tablosu gerektirdiğinden karmaşıklık
artmaz. Çoklu thread'li süreçler desteklenmediğinden bu
tasarım yeterlidir.

