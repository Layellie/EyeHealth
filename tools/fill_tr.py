import os
import sys
import xml.etree.ElementTree as ET

TR = {
    # AppController
    "EyeHealth — next break in %1": "EyeHealth — sonraki mola: %1",
    "Open EyeHealth": "EyeHealth'i Aç",
    "Resume": "Devam Et",
    "Pause": "Duraklat",
    "Quit": "Çıkış",
    # HomeView
    "Break — look far away": "Mola — uzağa bak",
    "Paused": "Duraklatıldı",
    "Waiting for fullscreen app": "Tam ekran uygulama bekleniyor",
    "Until next break": "Sonraki molaya",
    "WORK DURATION": "ÇALIŞMA SÜRESİ",
    "BREAK DURATION": "MOLA SÜRESİ",
    "10 min": "10 dk",
    "20 min": "20 dk",
    "30 min": "30 dk",
    "45 min": "45 dk",
    "60 min": "60 dk",
    "20 sec": "20 sn",
    "1 min": "1 dk",
    "5 min": "5 dk",
    "minutes": "dakika",
    "seconds": "saniye",
    "Custom": "Özel",
    "Break now": "Şimdi mola ver",
    # BreakOverlay
    "Look at something about 20 feet (6 meters) away.": "Yaklaşık 6 metre uzaktaki bir noktaya bak.",
    "Blink slowly 10 times to refresh your tear film.": "Gözyaşı filmini tazelemek için 10 kez yavaşça göz kırp.",
    "Roll your eyes gently in a full circle, both directions.": "Gözlerini iki yönde de nazikçe tam bir daire çizerek döndür.",
    "Focus on your fingertip, then on the farthest object you can see.": "Önce parmak ucuna, sonra görebildiğin en uzak nesneye odaklan.",
    "Close your eyes tightly for two seconds, then relax them.": "Gözlerini iki saniye sıkıca kapat, sonra gevşet.",
    "Stand up and stretch — your back needs breaks too.": "Ayağa kalk ve esne — sırtının da molaya ihtiyacı var.",
    "Skip break": "Molayı atla",
    "+5 minutes": "+5 dakika",
    # SettingsView
    "Settings": "Ayarlar",
    "LANGUAGE": "DİL",
    "WHEN A FULLSCREEN APP IS ACTIVE": "TAM EKRAN UYGULAMA AÇIKKEN",
    "Postpone the break silently": "Molayı sessizce ertele",
    "The break waits until you leave fullscreen. No interruption at all.": "Mola, tam ekrandan çıkana kadar bekler. Hiç rahatsız edilmezsin.",
    "Play a soft chime only": "Sadece kısa bir bildirim sesi çal",
    "You hear a short sound when it's time, the break itself waits.": "Vakit geldiğinde kısa bir ses duyarsın, molanın kendisi bekler.",
    "Show the break anyway": "Molayı yine de göster",
    "The break overlay appears even over games and videos.": "Mola ekranı oyunların ve videoların üzerinde de görünür.",
    "Chime when a break starts": "Mola başlarken ses çal",
    "Start with Windows": "Windows ile başlat",
    "Start minimized to tray": "Tepsiye küçültülmüş başlat",
    "👁  Eye Health Guide": "👁  Göz Sağlığı Rehberi",
    "EyeHealth v%1 — open source, MIT": "EyeHealth v%1 — açık kaynak, MIT",
    # GuideView
    "Eye Health Guide": "Göz Sağlığı Rehberi",
    "The 20-20-20 rule": "20-20-20 kuralı",
    "Every 20 minutes, look at something about 20 feet (6 meters) away for at least 20 seconds. The 20-20-20 rule is a commonly recommended habit that may help reduce digital eye strain.":
        "Her 20 dakikada bir, en az 20 saniye boyunca yaklaşık 6 metre uzaktaki bir noktaya bak. 20-20-20 kuralı, dijital göz yorgunluğunu azaltmaya yardımcı olmak için yaygın olarak önerilen pratik bir alışkanlıktır.",
    "Blink — really": "Göz kırp — gerçekten",
    "Prolonged screen focus may significantly reduce blink frequency and contribute to dry eyes. Make a habit of slow, complete blinks, especially when reading or gaming.":
        "Ekrana uzun süre odaklanmak göz kırpma sıklığını önemli ölçüde azaltabilir ve göz kuruluğuna katkıda bulunabilir. Özellikle okurken ve oyun oynarken yavaş ve tam göz kırpmayı alışkanlık edin.",
    "Screen distance and position": "Ekran mesafesi ve konumu",
    "Keep the screen 50–70 cm from your eyes, with its top edge at or slightly below eye level. Looking slightly downward exposes less eye surface and may help reduce dryness.":
        "Ekranı gözlerinden 50–70 cm uzakta, üst kenarı göz hizasında veya biraz altında tut. Hafif aşağı bakmak göz yüzeyini daha az açıkta bırakır ve kuruluğu azaltmaya yardımcı olabilir.",
    "Lighting and brightness": "Aydınlatma ve parlaklık",
    "Match screen brightness to the room: the screen should not glow like a lamp in a dark room, nor look washed out under sunlight. Avoid light sources reflecting directly on the screen.":
        "Ekran parlaklığını odaya göre ayarla: ekran karanlık odada lamba gibi parlamamalı, güneş ışığında da soluk görünmemeli. Işık kaynaklarının ekrana doğrudan yansımasından kaçın.",
    "Signs of digital eye strain": "Dijital göz yorgunluğu belirtileri",
    "Burning or stinging eyes, blurred vision at the end of the day, headaches around the forehead, and neck or shoulder pain can be signs of digital eye strain. They may improve with regular breaks and proper screen setup.":
        "Gözlerde yanma veya batma, gün sonunda bulanık görme, alın çevresinde baş ağrısı ile boyun veya omuz ağrısı dijital göz yorgunluğu belirtileri olabilir. Düzenli molalar ve doğru ekran düzeniyle hafifleyebilirler.",
    "When to see a doctor": "Ne zaman doktora gitmeli",
    "If you have persistent pain, double vision, sensitivity to light, or dryness that does not improve with breaks and artificial tears, see an ophthalmologist. EyeHealth is not a medical device and does not replace professional medical advice.":
        "Sürekli ağrı, çift görme, ışığa hassasiyet ya da molalara ve suni gözyaşına rağmen geçmeyen kuruluk varsa bir göz hekimine görün. EyeHealth tıbbi bir cihaz değildir ve profesyonel sağlık tavsiyesinin yerini tutmaz.",
    # FirstRunWizard
    "Welcome to EyeHealth": "EyeHealth'e Hoş Geldin",
    "Regular short breaks may help reduce digital eye strain. Let's set things up in three quick steps.":
        "Düzenli kısa molalar dijital göz yorgunluğunu azaltmaya yardımcı olabilir. Üç hızlı adımda her şeyi ayarlayalım.",
    "How often do you want breaks?": "Ne sıklıkla mola istersin?",
    "What should happen when you're in fullscreen — a game, movie or presentation?":
        "Tam ekrandayken — oyun, film veya sunum — ne olsun?",
    "Back": "Geri",
    "Next": "İleri",
    "Start taking breaks": "Mola vermeye başla",
}

path = os.path.join(os.path.dirname(__file__), "..", "i18n", "eyehealth_tr.ts")
tree = ET.parse(path)
missing = []
for msg in tree.getroot().iter("message"):
    src = msg.find("source").text or ""
    tr = msg.find("translation")
    if src in TR:
        tr.text = TR[src]
        tr.attrib.pop("type", None)
    else:
        missing.append(src)
tree.write(path, encoding="utf-8", xml_declaration=True)
if missing:
    print("UNTRANSLATED:")
    for m in missing:
        print(" -", m)
    sys.exit(1)
print("all translated")
