// In which constellation a place of the sky lies: cards say it of everything beyond the Solar System.
// The borders are those of the astronomers of the world (IAU, 1930), as Roman wrote them down in 1987: https://cdsarc.cds.unistra.fr/viz-bin/Cat?VI/42
// The names stand here and not in atlas/lang: they are a table, and sentences ask for a case or an article of their own.
//
//   const s = GenesisSkies({T});
//   s.name(ra, dec)     degrees, J2000: «Лебедя», "Cygnus", «du Cygne», as it stands in «в созвездии {n}»
//   s.line(ra, dec)     a whole sentence to stand behind another, with the space between them;   GenesisSkies.at(ra, dec)  the three letters
((root)=>{
'use strict';
// From hour, to hour, southern border in degrees, equinox of 1875; from the north down, the first that fits.
const ZONES='0 24 88 UMi;8 14.5 86.5 UMi;21 23 86.1667 UMi;18 21 86 UMi;0 8 85 Cep;9.1667 10.6667 82 Cam;0 5 80 Cep;10.6667 14.5 80 Cam;17.5 18 80 UMi;20.1667 21 80 Dra;0 3.5083 77 Cep;11.5 13.5833 77 Cam;16.5333 17.5 75 UMi;20.1667 20.6667 75 Cep;7.9667 9.1667 73.5 Cam;9.1667 11.3333 73.5 Dra;13 16.5333 70 UMi;3.1 3.4167 68 Cas;20.4167 20.6667 67 Dra;11.3333 12 66.5 Dra;0 0.3333 66 Cep;14 15.6667 66 UMi;23.5833 24 66 Cep;12 13.5 64 Dra;13.5 14.4167 63 Dra;23.1667 23.5833 63 Cep;6.1 7 62 Cam;20 20.4167 61.5 Dra;20.5367 20.6 60.9167 Cep;7 7.9667 60 Cam;7.9667 8.4167 60 UMa;19.7667 20 59.5 Dra;20 20.5367 59.5 Cep;22.8667 23.1667 59.0833 Cep;0 2.4333 58.5 Cas;19.4167 19.7667 58 Dra;1.7 1.9083 57.5 Cas;2.4333 3.1 57 Cas;3.1 3.1667 57 Cam;22.3167 22.8667 56.25 Cep;5 6.1 56 Cam;14.0333 14.4167 55.5 UMa;14.4167 19.4167 55.5 Dra;3.1667 3.3333 55 Cam;22.1333 22.3167 55 Cep;20.6 21.9667 54.8333 Cep;0 1.7 54 Cas;6.1 6.5 54 Lyn;12.0833 13.5 53 UMa;15.25 15.75 53 Dra;21.9667 22.1333 52.75 Cep;3.3333 5 52.5 Cam;22.8667 23.3333 52.5 Cas;15.75 17 51.5 Dra;2.0417 2.5167 50.5 Per;17 18.2333 50.5 Dra;0 1.3667 50 Cas;1.3667 1.6667 50 Per;6.5 6.8 50 Lyn;23.3333 24 50 Cas;13.5 14.0333 48.5 UMa;0 1.1167 48 Cas;23.5833 24 48 Cas;18.175 18.2333 47.5 Her;18.2333 19.0833 47.5 Dra;19.0833 19.1667 47.5 Cyg;1.6667 2.0417 47 Per;8.4167 9.1667 47 UMa;0.1667 0.8667 46 Cas;12 12.0833 45 UMa;6.8 7.3667 44.5 Lyn;21.9083 21.9667 44 Cyg;21.875 21.9083 43.75 Cyg;19.1667 19.4 43.5 Cyg;9.1667 10.1667 42 UMa;10.1667 10.7833 40 UMa;15.4333 15.75 40 Boo;15.75 16.3333 40 Her;9.25 9.5833 39.75 Lyn;0 2.5167 36.75 And;2.5167 2.5667 36.75 Per;19.3583 19.4 36.5 Lyr;4.5 4.6917 36 Per;21.7333 21.875 36 Cyg;21.875 22 36 Lac;6.5333 7.3667 35.5 Aur;7.3667 7.75 35.5 Lyn;0 2 35 And;22 22.8167 35 Lac;22.8167 22.8667 34.5 Lac;22.8667 23.5 34.5 And;2.5667 2.7167 34 Per;10.7833 11 34 UMa;12 12.3333 34 CVn;7.75 9.25 33.5 Lyn;9.25 9.8833 33.5 LMi;0.7167 1.4083 33 And;15.1833 15.4333 33 Boo;23.5 23.75 32.0833 And;12.3333 13.25 32 CVn;23.75 24 31.3333 And;13.9583 14.0333 30.75 CVn;2.4167 2.7167 30.6667 Tri;2.7167 4.5 30.6667 Per;4.5 4.75 30 Aur;18.175 19.3583 30 Lyr;11 12 29 UMa;19.6667 20.9167 29 Cyg;4.75 5.8833 28.5 Aur;9.8833 10.5 28.5 LMi;13.25 13.9583 28.5 CVn;0 0.0667 28 And;1.4083 1.6667 28 Tri;5.8833 6.5333 28 Aur;7.8833 8 28 Gem;20.9167 21.7333 28 Cyg;19.2583 19.6667 27.5 Cyg;1.9167 2.4167 27.25 Tri;16.1667 16.3333 27 CrB;15.0833 15.1833 26 Boo;15.1833 16.1667 26 CrB;18.3667 18.8667 26 Lyr;10.75 11 25.5 LMi;18.8667 19.2583 25.5 Lyr;1.6667 1.9167 25 Tri;0.7167 0.85 23.75 Psc;10.5 10.75 23.5 LMi;21.25 21.4167 23.5 Vul;5.7 5.8833 22.8333 Tau;0.0667 0.1417 22 And;15.9167 16.0333 22 Ser;5.8833 6.2167 21.5 Gem;19.8333 20.25 21.25 Vul;18.8667 19.25 21.0833 Vul;0.1417 0.85 21 And;20.25 20.5667 20.5 Vul;7.8083 7.8833 20 Gem;20.5667 21.25 19.5 Vul;19.25 19.8333 19.1667 Vul;3.2833 3.3667 19 Ari;18.8667 19 18.5 Sge;5.7 5.7667 18 Ori;6.2167 6.3083 17.5 Gem;19 19.8333 16.1667 Sge;4.9667 5.3333 16 Tau;15.9167 16.0833 16 Her;19.8333 20.25 15.75 Sge;4.6167 4.9667 15.5 Tau;5.3333 5.6 15.5 Tau;12.8333 13.5 15 Com;17.25 18.25 14.3333 Her;11.8667 12.8333 14 Com;7.5 7.8083 13.5 Gem;16.75 17.25 12.8333 Her;0 0.1417 12.5 Peg;5.6 5.7667 12.5 Tau;7 7.5 12.5 Gem;21.1167 21.3333 12.5 Peg;6.3083 6.9333 12 Gem;18.25 18.8667 12 Her;20.875 21.05 11.8333 Del;21.05 21.1167 11.8333 Peg;11.5167 11.8667 11 Leo;6.2417 6.3083 10 Ori;6.9333 7 10 Gem;7.8083 7.925 10 Cnc;23.8333 24 10 Peg;1.6667 3.2833 9.9167 Ari;20.1417 20.3 8.5 Del;13.5 15.0833 8 Boo;22.75 23.8333 7.5 Peg;7.925 9.25 7 Cnc;9.25 10.75 7 Leo;18.25 18.6622 6.25 Oph;18.6622 18.8667 6.25 Aql;20.8333 20.875 6 Del;7 7.0167 5.5 CMi;18.25 18.425 4.5 Ser;16.0833 16.75 4 Her;18.25 18.425 3 Oph;21.4667 21.6667 2.75 Peg;0 2 2 Psc;18.5833 18.8667 2 Ser;20.3 20.8333 2 Del;20.8333 21.3333 2 Equ;21.3333 21.4667 2 Peg;22 22.75 2 Peg;21.6667 22 1.75 Peg;7.0167 7.2 1.5 CMi;3.5833 4.6167 0 Tau;4.6167 4.6667 0 Ori;7.2 8.0833 0 CMi;14.6667 15.0833 0 Vir;17.8333 18.25 0 Oph;2.65 3.2833 -1.75 Cet;3.2833 3.5833 -1.75 Tau;15.0833 16.2667 -3.25 Ser;4.6667 5.0833 -4 Ori;5.8333 6.2417 -4 Ori;17.8333 17.9667 -4 Ser;18.25 18.5833 -4 Ser;18.5833 18.8667 -4 Aql;22.75 23.8333 -4 Psc;10.75 11.5167 -6 Leo;11.5167 11.8333 -6 Vir;0 0.3333 -7 Psc;23.8333 24 -7 Psc;14.25 14.6667 -8 Vir;15.9167 16.2667 -8 Oph;20 20.5333 -9 Aql;21.3333 21.8667 -9 Aqr;17.1667 17.9667 -10 Oph;5.8333 8.0833 -11 Mon;4.9167 5.0833 -11 Eri;5.0833 5.8333 -11 Ori;8.0833 8.3667 -11 Hya;9.5833 10.75 -11 Sex;11.8333 12.8333 -11 Vir;17.5833 17.6667 -11.6667 Oph;18.8667 20 -12.0333 Aql;4.8333 4.9167 -14.5 Eri;20.5333 21.3333 -15 Aqr;17.1667 18.25 -16 Ser;18.25 18.8667 -16 Sct;8.3667 8.5833 -17 Hya;16.2667 16.375 -18.25 Oph;8.5833 9.0833 -19 Hya;10.75 10.8333 -19 Crt;16.2667 16.375 -19.25 Sco;15.6667 15.9167 -20 Lib;12.5833 12.8333 -22 Crv;12.8333 14.25 -22 Vir;9.0833 9.75 -24 Hya;1.6667 2.65 -24.3833 Cet;2.65 3.75 -24.3833 Eri;10.8333 11.8333 -24.5 Crt;11.8333 12.5833 -24.5 Crv;14.25 14.9167 -24.5 Lib;16.2667 16.75 -24.5833 Oph;0 1.6667 -25.5 Cet;21.3333 21.8667 -25.5 Cap;21.8667 23.8333 -25.5 Aqr;23.8333 24 -25.5 Cet;9.75 10.25 -26.5 Hya;4.7 4.8333 -27.25 Eri;4.8333 6.1167 -27.25 Lep;20 21.3333 -28 Cap;10.25 10.5833 -29.1667 Hya;12.5833 14.9167 -29.5 Hya;14.9167 15.6667 -29.5 Lib;15.6667 16 -29.5 Sco;4.5833 4.7 -30 Eri;16.75 17.6 -30 Oph;17.6 17.8333 -30 Sgr;10.5833 10.8333 -31.1667 Hya;6.1167 7.3667 -33 CMa;12.25 12.5833 -33 Hya;10.8333 12.25 -35 Hya;3.5 3.75 -36 For;8.3667 9.3667 -36.75 Pyx;4.2667 4.5833 -37 Eri;17.8333 19.1667 -37 Sgr;21.3333 23 -37 PsA;23 23.3333 -37 Scl;3 3.5 -39.5833 For;9.3667 11 -39.75 Ant;0 1.6667 -40 Scl;1.6667 3 -40 For;3.8667 4.2667 -40 Eri;23.3333 24 -40 Scl;14.1667 14.9167 -42 Cen;15.6667 16 -42 Lup;16 16.4208 -42 Sco;4.8333 5 -43 Cae;5 6.5833 -43 Col;8 8.3667 -43 Pup;3.4167 3.8667 -44 Eri;16.4208 17.8333 -45.5 Sco;17.8333 19.1667 -45.5 CrA;19.1667 20.3333 -45.5 Sgr;20.3333 21.3333 -45.5 Mic;3 3.4167 -46 Eri;4.5 4.8333 -46.5 Cae;15.3333 15.6667 -48 Lup;0 2.3333 -48.1667 Phe;2.6667 3 -49 Eri;4.0833 4.2667 -49 Hor;4.2667 4.5 -49 Cae;21.3333 22 -50 Gru;6 8 -50.75 Pup;8 8.1667 -50.75 Vel;2.4167 2.6667 -51 Eri;3.8333 4.0833 -51 Hor;0 1.8333 -51.5 Phe;6 6.1667 -52.5 Car;8.1667 8.45 -53 Vel;3.5 3.8333 -53.1667 Hor;3.8333 4 -53.1667 Dor;0 1.5833 -53.5 Phe;2.1667 2.4167 -54 Eri;4.5 5 -54 Pic;15.05 15.3333 -54 Lup;8.45 8.8333 -54.5 Vel;6.1667 6.5 -55 Car;11.8333 12.8333 -55 Cen;14.1667 15.05 -55 Lup;15.05 15.3333 -55 Nor;4 4.3333 -56.5 Dor;8.8333 11 -56.5 Vel;11 11.25 -56.5 Cen;17.5 18 -57 Ara;18 20.3333 -57 Tel;22 23.3333 -57 Gru;3.2 3.5 -57.5 Hor;5 5.5 -57.5 Pic;6.5 6.8333 -58 Car;0 1.3333 -58.5 Phe;1.3333 2.1667 -58.5 Eri;23.3333 24 -58.5 Phe;4.3333 4.5833 -59 Dor;15.3333 16.4208 -60 Nor;20.3333 21.3333 -60 Ind;5.5 6 -61 Pic;15.1667 15.3333 -61 Cir;16.4208 16.5833 -61 Ara;14.9167 15.1667 -63.5833 Cir;16.5833 16.75 -63.5833 Ara;6 6.8333 -64 Pic;6.8333 9.0333 -64 Car;11.25 11.8333 -64 Cen;11.8333 12.8333 -64 Cru;12.8333 14.5333 -64 Cen;13.5 13.6667 -65 Cir;16.75 16.8333 -65 Ara;2.1667 3.2 -67.5 Hor;3.2 4.5833 -67.5 Ret;14.75 14.9167 -67.5 Cir;16.8333 17.5 -67.5 Ara;17.5 18 -67.5 Pav;22 23.3333 -67.5 Tuc;4.5833 6.5833 -70 Dor;13.6667 14.75 -70 Cir;14.75 17 -70 TrA;0 1.3333 -75 Tuc;3.5 4.5833 -75 Hyi;6.5833 9.0333 -75 Vol;9.0333 11.25 -75 Car;11.25 13.6667 -75 Mus;18 21.3333 -75 Pav;21.3333 23.3333 -75 Ind;23.3333 24 -75 Tuc;0.75 1.3333 -76 Tuc;0 3.5 -82.5 Hyi;7.6667 13.6667 -82.5 Cha;13.6667 18 -82.5 Aps;3.5 7.6667 -85 Men;0 24 -90 Oct'.split(';').map(s=>{const p=s.split(' ');return [+p[0],+p[1],+p[2],p[3]];});
const LANGS=['ru','en','de','fr','es','pt','zh','ja'];
const NAMES=new Map(`And|Андромеды|Andromeda|Andromeda|d’Andromède|de Andrómeda|de Andrômeda|仙女座|アンドロメダ座
Ant|Насоса|Antlia|Luftpumpe|de la Machine pneumatique|de la Máquina Neumática|da Máquina Pneumática|唧筒座|ポンプ座
Aps|Райской Птицы|Apus|Paradiesvogel|de l’Oiseau de paradis|del Ave del Paraíso|da Ave do Paraíso|天燕座|ふうちょう座
Aql|Орла|Aquila|Adler|de l’Aigle|del Águila|da Águia|天鹰座|わし座
Aqr|Водолея|Aquarius|Wassermann|du Verseau|de Acuario|de Aquário|宝瓶座|みずがめ座
Ara|Жертвенника|Ara|Altar|de l’Autel|del Altar|do Altar|天坛座|さいだん座
Ari|Овна|Aries|Widder|du Bélier|de Aries|de Áries|白羊座|おひつじ座
Aur|Возничего|Auriga|Fuhrmann|du Cocher|del Cochero|do Cocheiro|御夫座|ぎょしゃ座
Boo|Волопаса|Boötes|Bärenhüter|du Bouvier|del Boyero|do Boieiro|牧夫座|うしかい座
CMa|Большого Пса|Canis Major|Großer Hund|du Grand Chien|del Can Mayor|do Cão Maior|大犬座|おおいぬ座
CMi|Малого Пса|Canis Minor|Kleiner Hund|du Petit Chien|del Can Menor|do Cão Menor|小犬座|こいぬ座
CVn|Гончих Псов|Canes Venatici|Jagdhunde|des Chiens de chasse|de los Perros de Caza|dos Cães de Caça|猎犬座|りょうけん座
Cae|Резца|Caelum|Grabstichel|du Burin|del Cincel|do Cinzel|雕具座|ちょうこくぐ座
Cam|Жирафа|Camelopardalis|Giraffe|de la Girafe|de la Jirafa|da Girafa|鹿豹座|きりん座
Cap|Козерога|Capricornus|Steinbock|du Capricorne|de Capricornio|de Capricórnio|摩羯座|やぎ座
Car|Киля|Carina|Kiel des Schiffs|de la Carène|de la Quilla|da Carina|船底座|りゅうこつ座
Cas|Кассиопеи|Cassiopeia|Kassiopeia|de Cassiopée|de Casiopea|de Cassiopeia|仙后座|カシオペヤ座
Cen|Центавра|Centaurus|Zentaur|du Centaure|del Centauro|do Centauro|半人马座|ケンタウルス座
Cep|Цефея|Cepheus|Kepheus|de Céphée|de Cefeo|de Cefeu|仙王座|ケフェウス座
Cet|Кита|Cetus|Walfisch|de la Baleine|de la Ballena|da Baleia|鲸鱼座|くじら座
Cha|Хамелеона|Chamaeleon|Chamäleon|du Caméléon|del Camaleón|do Camaleão|蝘蜓座|カメレオン座
Cir|Циркуля|Circinus|Zirkel|du Compas|del Compás|do Compasso|圆规座|コンパス座
Cnc|Рака|Cancer|Krebs|du Cancer|de Cáncer|de Câncer|巨蟹座|かに座
Col|Голубя|Columba|Taube|de la Colombe|de la Paloma|da Pomba|天鸽座|はと座
Com|Волос Вероники|Coma Berenices|Haar der Berenike|de la Chevelure de Bérénice|de la Cabellera de Berenice|da Cabeleira de Berenice|后发座|かみのけ座
CrA|Южной Короны|Corona Australis|Südliche Krone|de la Couronne australe|de la Corona Austral|da Coroa Austral|南冕座|みなみのかんむり座
CrB|Северной Короны|Corona Borealis|Nördliche Krone|de la Couronne boréale|de la Corona Boreal|da Coroa Boreal|北冕座|かんむり座
Crt|Чаши|Crater|Becher|de la Coupe|de la Copa|da Taça|巨爵座|コップ座
Cru|Южного Креста|Crux|Kreuz des Südens|de la Croix du Sud|de la Cruz del Sur|do Cruzeiro do Sul|南十字座|みなみじゅうじ座
Crv|Ворона|Corvus|Rabe|du Corbeau|del Cuervo|do Corvo|乌鸦座|からす座
Cyg|Лебедя|Cygnus|Schwan|du Cygne|del Cisne|do Cisne|天鹅座|はくちょう座
Del|Дельфина|Delphinus|Delfin|du Dauphin|del Delfín|do Delfim|海豚座|いるか座
Dor|Золотой Рыбы|Dorado|Schwertfisch|de la Dorade|de la Dorada|do Dourado|剑鱼座|かじき座
Dra|Дракона|Draco|Drache|du Dragon|del Dragón|do Dragão|天龙座|りゅう座
Equ|Малого Коня|Equuleus|Füllen|du Petit Cheval|del Caballito|do Cavalo Menor|小马座|こうま座
Eri|Эридана|Eridanus|Eridanus|de l’Éridan|de Erídano|de Erídano|波江座|エリダヌス座
For|Печи|Fornax|Chemischer Ofen|du Fourneau|del Horno|da Fornalha|天炉座|ろ座
Gem|Близнецов|Gemini|Zwillinge|des Gémeaux|de Géminis|de Gêmeos|双子座|ふたご座
Gru|Журавля|Grus|Kranich|de la Grue|de la Grulla|do Grou|天鹤座|つる座
Her|Геркулеса|Hercules|Herkules|d’Hercule|de Hércules|de Hércules|武仙座|ヘルクレス座
Hor|Часов|Horologium|Pendeluhr|de l’Horloge|del Reloj|do Relógio|时钟座|とけい座
Hya|Гидры|Hydra|Wasserschlange|de l’Hydre|de Hidra|da Hidra Fêmea|长蛇座|うみへび座
Hyi|Южной Гидры|Hydrus|Kleine Wasserschlange|de l’Hydre mâle|de Hidra Macho|da Hidra Macho|水蛇座|みずへび座
Ind|Индейца|Indus|Indianer|de l’Indien|del Indio|do Índio|印第安座|インディアン座
LMi|Малого Льва|Leo Minor|Kleiner Löwe|du Petit Lion|del León Menor|do Leão Menor|小狮座|こじし座
Lac|Ящерицы|Lacerta|Eidechse|du Lézard|del Lagarto|do Lagarto|蝎虎座|とかげ座
Leo|Льва|Leo|Löwe|du Lion|de Leo|do Leão|狮子座|しし座
Lep|Зайца|Lepus|Hase|du Lièvre|de la Liebre|da Lebre|天兔座|うさぎ座
Lib|Весов|Libra|Waage|de la Balance|de Libra|de Libra|天秤座|てんびん座
Lup|Волка|Lupus|Wolf|du Loup|del Lobo|do Lobo|豺狼座|おおかみ座
Lyn|Рыси|Lynx|Luchs|du Lynx|del Lince|do Lince|天猫座|やまねこ座
Lyr|Лиры|Lyra|Leier|de la Lyre|de la Lira|da Lira|天琴座|こと座
Men|Столовой Горы|Mensa|Tafelberg|de la Table|de la Mesa|da Mesa|山案座|テーブルさん座
Mic|Микроскопа|Microscopium|Mikroskop|du Microscope|del Microscopio|do Microscópio|显微镜座|けんびきょう座
Mon|Единорога|Monoceros|Einhorn|de la Licorne|del Unicornio|do Unicórnio|麒麟座|いっかくじゅう座
Mus|Мухи|Musca|Fliege|de la Mouche|de la Mosca|da Mosca|苍蝇座|はえ座
Nor|Наугольника|Norma|Winkelmaß|de la Règle|de la Escuadra|da Régua|矩尺座|じょうぎ座
Oct|Октанта|Octans|Oktant|de l’Octant|del Octante|do Oitante|南极座|はちぶんぎ座
Oph|Змееносца|Ophiuchus|Schlangenträger|d’Ophiuchus|de Ofiuco|de Ofiúco|蛇夫座|へびつかい座
Ori|Ориона|Orion|Orion|d’Orion|de Orión|de Órion|猎户座|オリオン座
Pav|Павлина|Pavo|Pfau|du Paon|del Pavo Real|do Pavão|孔雀座|くじゃく座
Peg|Пегаса|Pegasus|Pegasus|de Pégase|de Pegaso|de Pégaso|飞马座|ペガスス座
Per|Персея|Perseus|Perseus|de Persée|de Perseo|de Perseu|英仙座|ペルセウス座
Phe|Феникса|Phoenix|Phönix|du Phénix|del Fénix|da Fênix|凤凰座|ほうおう座
Pic|Живописца|Pictor|Maler|du Peintre|del Pintor|do Pintor|绘架座|がか座
PsA|Южной Рыбы|Piscis Austrinus|Südlicher Fisch|du Poisson austral|del Pez Austral|do Peixe Austral|南鱼座|みなみのうお座
Psc|Рыб|Pisces|Fische|des Poissons|de Piscis|de Peixes|双鱼座|うお座
Pup|Кормы|Puppis|Achterdeck des Schiffs|de la Poupe|de la Popa|da Popa|船尾座|とも座
Pyx|Компаса|Pyxis|Schiffskompass|de la Boussole|de la Brújula|da Bússola|罗盘座|らしんばん座
Ret|Сетки|Reticulum|Netz|du Réticule|del Retículo|do Retículo|网罟座|レチクル座
Scl|Скульптора|Sculptor|Bildhauer|du Sculpteur|del Escultor|do Escultor|玉夫座|ちょうこくしつ座
Sco|Скорпиона|Scorpius|Skorpion|du Scorpion|de Escorpio|de Escorpião|天蝎座|さそり座
Sct|Щита|Scutum|Schild|de l’Écu de Sobieski|del Escudo|do Escudo|盾牌座|たて座
Ser|Змеи|Serpens|Schlange|du Serpent|de la Serpiente|da Serpente|巨蛇座|へび座
Sex|Секстанта|Sextans|Sextant|du Sextant|del Sextante|do Sextante|六分仪座|ろくぶんぎ座
Sge|Стрелы|Sagitta|Pfeil|de la Flèche|de la Flecha|da Flecha|天箭座|や座
Sgr|Стрельца|Sagittarius|Schütze|du Sagittaire|de Sagitario|de Sagitário|人马座|いて座
Tau|Тельца|Taurus|Stier|du Taureau|de Tauro|do Touro|金牛座|おうし座
Tel|Телескопа|Telescopium|Fernrohr|du Télescope|del Telescopio|do Telescópio|望远镜座|ぼうえんきょう座
TrA|Южного Треугольника|Triangulum Australe|Südliches Dreieck|du Triangle austral|del Triángulo Austral|do Triângulo Austral|南三角座|みなみのさんかく座
Tri|Треугольника|Triangulum|Dreieck|du Triangle|del Triángulo|do Triângulo|三角座|さんかく座
Tuc|Тукана|Tucana|Tukan|du Toucan|del Tucán|do Tucano|杜鹃座|きょしちょう座
UMa|Большой Медведицы|Ursa Major|Großer Bär|de la Grande Ourse|de la Osa Mayor|da Ursa Maior|大熊座|おおぐま座
UMi|Малой Медведицы|Ursa Minor|Kleiner Bär|de la Petite Ourse|de la Osa Menor|da Ursa Menor|小熊座|こぐま座
Vel|Парусов|Vela|Segel des Schiffs|des Voiles|de la Vela|da Vela|船帆座|ほ座
Vir|Девы|Virgo|Jungfrau|de la Vierge|de Virgo|de Virgem|室女座|おとめ座
Vol|Летучей Рыбы|Volans|Fliegender Fisch|du Poisson volant|del Pez Volador|do Peixe Voador|飞鱼座|とびうお座
Vul|Лисички|Vulpecula|Füchschen|du Petit Renard|de la Zorra|da Raposa|狐狸座|こぎつね座`.split('\n').map(s=>{const p=s.split('|');return [p[0],p.slice(1)];}));
// From the equinox of 2000 to that of 1875: Lieske 1977.
const t=-1.25,AS=Math.PI/648e3,[z1,z2,th]=[(2306.2181+(.30188+.017998*t)*t)*t*AS,(2306.2181+(1.09468+.018203*t)*t)*t*AS,(2004.3109-(.42665+.041833*t)*t)*t*AS];
function at(ra,dec){
  const a=ra*Math.PI/180+z1,d=dec*Math.PI/180,x=Math.cos(d)*Math.sin(a),y=Math.cos(th)*Math.cos(d)*Math.cos(a)-Math.sin(th)*Math.sin(d),z=Math.sin(th)*Math.cos(d)*Math.cos(a)+Math.cos(th)*Math.sin(d);
  const h=((Math.atan2(x,y)+z2)*12/Math.PI+48)%24,s=Math.asin(Math.max(-1,Math.min(1,z)))*180/Math.PI;
  return (ZONES.find(q=>s>=q[2]&&h>=q[0]&&h<q[1])||[0,0,0,'Oct'])[3];
}
root.GenesisSkies=({T})=>{const name=(ra,dec)=>{const n=NAMES.get(at(ra,dec));return n[Math.max(0,LANGS.indexOf(T.code))];};return {name,line:(ra,dec)=>(/^(zh|ja)$/.test(T.code)?'':' ')+T('На нашем небе это созвездие {n}.',{n:name(ra,dec)})};};
root.GenesisSkies.at=at;
})(typeof window==='undefined'?globalThis:window);
