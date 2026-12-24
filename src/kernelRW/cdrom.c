// cdrom.c -- loads files from the disc, whole or through RenderWare's file functions, and reads merge files
//
// A merge file holds many small files, packed as UTL_Unpak reads them: the size of each stands 16 bytes in front of it. Its
// first entry is a list of names, one to a line, that ends with a '_'; the file at place i of the list is entry i + 1. While a
// merge file is set, its files are found before those on the disc.
//
// Data in it may be packed; "CMPR" or "CMP3" in front says so. A count byte n above 0 is followed by n bytes to copy, one below
// 0 by what to repeat -n times: one byte in CMPR, three in CMP3. A count of 0 ends the data.
//
// Files on the disc are looked up in a table of their places first. Those in a second table are checked against a sum after
// reading.

#include "common.h"

#define MAP_FILE_NUM 243    // our name

// files on the disc, with their first and last sectors and their lengths in sectors
MAPFile mapFile[MAP_FILE_NUM] = {
    { "\\CORS2\\C2H1.MRG;1", 39, 1912, 1874 },
    { "\\CORS2\\C2H2.MRG;1", 1913, 3872, 1960 },
    { "\\CORS2\\C2H3.MRG;1", 3873, 5892, 2020 },
    { "\\CORS2\\C2H4.MRG;1", 5893, 7407, 1515 },
    { "\\CORS2\\C2H5.MRG;1", 7408, 9245, 1838 },
    { "\\CORS2\\C2H6.MRG;1", 9246, 11122, 1877 },
    { "\\CORS2\\C2H7.MRG;1", 11123, 12923, 1801 },
    { "\\CORS2\\C2H8.MRG;1", 12924, 14731, 1808 },
    { "\\CORS2\\C2H9.MRG;1", 14732, 16696, 1965 },
    { "\\CORS2\\C2HA.MRG;1", 16697, 18148, 1452 },
    { "\\CORS2\\C2HB.MRG;1", 18149, 19915, 1767 },
    { "\\CORS2\\C2HC.MRG;1", 19916, 21837, 1922 },
    { "\\CORS2\\C2HD.MRG;1", 21838, 23511, 1674 },
    { "\\CORS2\\C2HE.MRG;1", 23512, 25323, 1812 },
    { "\\CORS2\\C2HF.MRG;1", 25324, 26852, 1529 },
    { "\\CORS2\\C2HG.MRG;1", 26853, 28651, 1799 },
    { "\\CORS2\\C2HH.MRG;1", 28652, 30819, 2168 },
    { "\\CORS2\\C2HI.MRG;1", 30820, 32674, 1855 },
    { "\\CORS2\\C2H0102.MRG;1", 32675, 32847, 173 },
    { "\\CORS2\\C2H0304.MRG;1", 32848, 33044, 197 },
    { "\\CORS2\\C2H0506.MRG;1", 33045, 33237, 193 },
    { "\\CORS2\\C2H0708.MRG;1", 33238, 33432, 195 },
    { "\\CORS2\\C2H0910.MRG;1", 33433, 33620, 188 },
    { "\\CORS2\\C2H1112.MRG;1", 33621, 33817, 197 },
    { "\\CORS2\\C2H1314.MRG;1", 33818, 34008, 191 },
    { "\\CORS2\\C2H1516.MRG;1", 34009, 34199, 191 },
    { "\\CORS2\\C2H1718.MRG;1", 34200, 34377, 178 },
    { "\\CORS3\\C3H1.MRG;1", 34378, 36011, 1634 },
    { "\\CORS3\\C3H2.MRG;1", 36012, 37473, 1462 },
    { "\\CORS3\\C3H3.MRG;1", 37474, 38954, 1481 },
    { "\\CORS3\\C3H4.MRG;1", 38955, 40640, 1686 },
    { "\\CORS3\\C3H5.MRG;1", 40641, 42231, 1591 },
    { "\\CORS3\\C3H6.MRG;1", 42232, 43873, 1642 },
    { "\\CORS3\\C3HB.MRG;1", 43874, 45767, 1894 },
    { "\\CORS3\\C3HI.MRG;1", 45768, 47547, 1780 },
    { "\\CORS3\\C3H9.MRG;1", 47548, 49193, 1646 },
    { "\\CORS3\\C3HA.MRG;1", 49194, 51134, 1941 },
    { "\\CORS3\\C3HH.MRG;1", 51135, 52820, 1686 },
    { "\\CORS3\\C3HF.MRG;1", 52821, 54477, 1657 },
    { "\\CORS3\\C3HD.MRG;1", 54478, 56142, 1665 },
    { "\\CORS3\\C3HE.MRG;1", 56143, 57829, 1687 },
    { "\\CORS3\\C3HC.MRG;1", 57830, 59744, 1915 },
    { "\\CORS3\\C3HG.MRG;1", 59745, 61234, 1490 },
    { "\\CORS3\\C3H0910.MRG;1", 61235, 61405, 171 },
    { "\\CORS3\\C3H1112.MRG;1", 61406, 61602, 197 },
    { "\\CORS3\\C3H1516.MRG;1", 61603, 61800, 198 },
    { "\\CORS3\\C3H1718.MRG;1", 61801, 61977, 177 },
    { "\\CORS3\\C3H8.MRG;1", 61978, 63748, 1771 },
    { "\\CORS3\\C3H0102.MRG;1", 63749, 63940, 192 },
    { "\\CORS3\\C3H0304.MRG;1", 63941, 64129, 189 },
    { "\\CORS3\\C3H0506.MRG;1", 64130, 64326, 197 },
    { "\\CORS3\\C3H0708.MRG;1", 64327, 64515, 189 },
    { "\\CORS3\\C3H1314.MRG;1", 64516, 64706, 191 },
    { "\\CORS3\\C3H7.MRG;1", 64707, 66727, 2021 },
    { "\\CORS1\\C1H0102.MRG;1", 66728, 66909, 182 },
    { "\\CORS1\\C1H7.MRG;1", 66910, 68284, 1375 },
    { "\\CORS1\\C1H9.MRG;1", 68285, 70316, 2032 },
    { "\\CORS1\\C1H8.MRG;1", 70317, 72111, 1795 },
    { "\\CORS1\\C1H3.MRG;1", 72112, 73735, 1624 },
    { "\\CORS1\\C1HA.MRG;1", 73736, 75351, 1616 },
    { "\\CORS1\\C1HC.MRG;1", 75352, 77265, 1914 },
    { "\\CORS1\\C1HD.MRG;1", 77266, 78802, 1537 },
    { "\\CORS1\\C1HE.MRG;1", 78803, 80921, 2119 },
    { "\\CORS1\\C1H0708.MRG;1", 80922, 81100, 179 },
    { "\\CORS1\\C1H0910.MRG;1", 81101, 81270, 170 },
    { "\\CORS1\\C1H1112.MRG;1", 81271, 81467, 197 },
    { "\\CORS1\\C1H1314.MRG;1", 81468, 81665, 198 },
    { "\\CORS1\\C1H0304.MRG;1", 81666, 81861, 196 },
    { "\\CORS1\\C1H0506.MRG;1", 81862, 82047, 186 },
    { "\\CORS1\\C1H1516.MRG;1", 82048, 82243, 196 },
    { "\\CORS1\\C1H1718.MRG;1", 82244, 82424, 181 },
    { "\\CORS1\\C1H2.MRG;1", 82425, 83975, 1551 },
    { "\\CORS1\\C1HF.MRG;1", 83976, 85596, 1621 },
    { "\\CORS1\\C1HG.MRG;1", 85597, 87121, 1525 },
    { "\\CORS1\\C1H5.MRG;1", 87122, 89242, 2121 },
    { "\\CORS1\\C1HH.MRG;1", 89243, 90685, 1443 },
    { "\\CORS1\\C1HI.MRG;1", 90686, 92916, 2231 },
    { "\\CORS1\\C1H4.MRG;1", 92917, 95133, 2217 },
    { "\\CORS1\\C1H6.MRG;1", 95134, 96924, 1791 },
    { "\\CORS1\\C1H1.MRG;1", 96925, 99121, 2197 },
    { "\\CORS1\\C1HB.MRG;1", 99122, 100939, 1818 },
    { "\\SOUND\\JAMDATA\\GOLFPLAY.BDS;1", 100940, 101612, 673 },
    { "\\SOUND\\JAMDATA\\GOLFSHHN.BDS;1", 101613, 101718, 106 },
    { "\\SOUND\\JAMDATA\\GOLFPLAY.HDS;1", 101719, 101728, 10 },
    { "\\SOUND\\JAMDATA\\GOLFSHHN.HDS;1", 101729, 101731, 3 },
    { "\\SOUND\\JAMDATA\\GOLFPLAY.SQS;1", 101732, 101733, 2 },
    { "\\SOUND\\DATA\\PLAY1.INT;1", 101734, 124023, 22290 },
    { "\\SOUND\\DATA\\PLAY2.INT;1", 124024, 141495, 17472 },
    { "\\SOUND\\DATA\\PLAY3.INT;1", 141496, 164173, 22678 },
    { "\\SOUND\\DATA\\JIKKYO.VGS;1", 164174, 167767, 3594 },
    { "\\SOUND\\DATA\\GOLFENG2.VGS;1", 167768, 171431, 3664 },
    { "\\TEXTURES\\OPENING.MRG;1", 171432, 172997, 1566 },
    { "\\TEXTURES\\MEM\\MS1\\MSG00.PNG;1", 172998, 173009, 12 },
    { "\\TEXTURES\\MEM\\MS1\\MSG01.PNG;1", 173010, 173014, 5 },
    { "\\TEXTURES\\MEM\\MS1\\MSG02.PNG;1", 173015, 173017, 3 },
    { "\\TEXTURES\\MEM\\MS1\\MSG03.PNG;1", 173018, 173029, 12 },
    { "\\TEXTURES\\MEM\\MS1\\MSG04.PNG;1", 173030, 173041, 12 },
    { "\\TEXTURES\\MEM\\MS1\\MSG05.PNG;1", 173042, 173053, 12 },
    { "\\TEXTURES\\MEM\\MS1\\MSG06.PNG;1", 173054, 173065, 12 },
    { "\\TEXTURES\\MEM\\MS1\\MSG07.PNG;1", 173066, 173077, 12 },
    { "\\TEXTURES\\MEM\\MS1\\MSG08.PNG;1", 173078, 173089, 12 },
    { "\\TEXTURES\\MEM\\MS1\\MSG09.PNG;1", 173090, 173101, 12 },
    { "\\TEXTURES\\MEM\\MS1\\MSG10.PNG;1", 173102, 173106, 5 },
    { "\\TEXTURES\\MEM\\MS1\\MSG11.PNG;1", 173107, 173111, 5 },
    { "\\TEXTURES\\MEM\\MS1\\MSG12.PNG;1", 173112, 173122, 11 },
    { "\\TEXTURES\\MEM\\MS1\\MSG13.PNG;1", 173123, 173130, 8 },
    { "\\TEXTURES\\MEM\\MS1\\MSG14.PNG;1", 173131, 173138, 8 },
    { "\\TEXTURES\\MEM\\MS1\\MSG15.PNG;1", 173139, 173146, 8 },
    { "\\TEXTURES\\MEM\\MS1\\MSG16.PNG;1", 173147, 173153, 7 },
    { "\\TEXTURES\\MEM\\MS1\\MSG17.PNG;1", 173154, 173160, 7 },
    { "\\TEXTURES\\MEM\\MS1\\MSG18.PNG;1", 173161, 173167, 7 },
    { "\\TEXTURES\\MEM\\MS1\\MSG19.PNG;1", 173168, 173176, 9 },
    { "\\TEXTURES\\MEM\\MS1\\MSG20.PNG;1", 173177, 173185, 9 },
    { "\\TEXTURES\\MEM\\MS1\\MSG21.PNG;1", 173186, 173195, 10 },
    { "\\TEXTURES\\MEM\\MS2\\MSG22.PNG;1", 173196, 173202, 7 },
    { "\\TEXTURES\\MEM\\MS2\\MSG23.PNG;1", 173203, 173210, 8 },
    { "\\TEXTURES\\MEM\\MS2\\MSG24.PNG;1", 173211, 173219, 9 },
    { "\\TEXTURES\\MEM\\MS2\\MSG25.PNG;1", 173220, 173223, 4 },
    { "\\TEXTURES\\MEM\\MS2\\MSG26.PNG;1", 173224, 173231, 8 },
    { "\\TEXTURES\\MEM\\MS2\\MSG27.PNG;1", 173232, 173239, 8 },
    { "\\TEXTURES\\MEM\\MS2\\MSG28.PNG;1", 173240, 173247, 8 },
    { "\\TEXTURES\\MEM\\MS2\\MSG29.PNG;1", 173248, 173261, 14 },
    { "\\TEXTURES\\MEM\\MS2\\MSG30.PNG;1", 173262, 173272, 11 },
    { "\\TEXTURES\\MEM\\MS2\\MSG31.PNG;1", 173273, 173283, 11 },
    { "\\TEXTURES\\MEM\\MS2\\MSG32.PNG;1", 173284, 173294, 11 },
    { "\\TEXTURES\\MEM\\MS2\\MSG33.PNG;1", 173295, 173298, 4 },
    { "\\TEXTURES\\MEM\\MS2\\MSG34.PNG;1", 173299, 173302, 4 },
    { "\\TEXTURES\\MEM\\MS2\\MSG35.PNG;1", 173303, 173305, 3 },
    { "\\TEXTURES\\MEM\\MS2\\MSG36.PNG;1", 173306, 173308, 3 },
    { "\\TEXTURES\\MEM\\MS2\\MSG37.PNG;1", 173309, 173310, 2 },
    { "\\TEXTURES\\MEM\\MS2\\MSG38.PNG;1", 173311, 173314, 4 },
    { "\\TEXTURES\\MEM\\MS2\\MSG39.PNG;1", 173315, 173322, 8 },
    { "\\TEXTURES\\MEM\\MS2\\MSG40.PNG;1", 173323, 173332, 10 },
    { "\\TEXTURES\\MEM\\MS2\\MSG41.PNG;1", 173333, 173344, 12 },
    { "\\TEXTURES\\MEM\\MS2\\MSG42.PNG;1", 173345, 173353, 9 },
    { "\\TEXTURES\\MEM\\MS2\\MSG43.PNG;1", 173354, 173360, 7 },
    { "\\TEXTURES\\MEM\\MS2\\MSG44.PNG;1", 173361, 173372, 12 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG00.PNG;1", 173373, 173380, 8 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG01.PNG;1", 173381, 173385, 5 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG02.PNG;1", 173386, 173388, 3 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG03.PNG;1", 173389, 173396, 8 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG04.PNG;1", 173397, 173404, 8 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG05.PNG;1", 173405, 173412, 8 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG06.PNG;1", 173413, 173420, 8 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG07.PNG;1", 173421, 173428, 8 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG08.PNG;1", 173429, 173436, 8 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG09.PNG;1", 173437, 173444, 8 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG10.PNG;1", 173445, 173449, 5 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG11.PNG;1", 173450, 173454, 5 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG12.PNG;1", 173455, 173462, 8 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG13.PNG;1", 173463, 173470, 8 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG14.PNG;1", 173471, 173478, 8 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG15.PNG;1", 173479, 173486, 8 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG16.PNG;1", 173487, 173493, 7 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG17.PNG;1", 173494, 173499, 6 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG18.PNG;1", 173500, 173506, 7 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG19.PNG;1", 173507, 173515, 9 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG20.PNG;1", 173516, 173524, 9 },
    { "\\TEXTURES\\MEM\\MS1B\\MSG21.PNG;1", 173525, 173531, 7 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG22.PNG;1", 173532, 173537, 6 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG23.PNG;1", 173538, 173545, 8 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG24.PNG;1", 173546, 173554, 9 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG25.PNG;1", 173555, 173558, 4 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG26.PNG;1", 173559, 173566, 8 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG27.PNG;1", 173567, 173574, 8 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG28.PNG;1", 173575, 173580, 6 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG29.PNG;1", 173581, 173589, 9 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG30.PNG;1", 173590, 173597, 8 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG31.PNG;1", 173598, 173605, 8 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG32.PNG;1", 173606, 173613, 8 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG33.PNG;1", 173614, 173617, 4 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG34.PNG;1", 173618, 173621, 4 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG35.PNG;1", 173622, 173624, 3 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG36.PNG;1", 173625, 173627, 3 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG37.PNG;1", 173628, 173629, 2 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG38.PNG;1", 173630, 173633, 4 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG39.PNG;1", 173634, 173641, 8 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG40.PNG;1", 173642, 173651, 10 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG41.PNG;1", 173652, 173659, 8 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG42.PNG;1", 173660, 173665, 6 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG43.PNG;1", 173666, 173672, 7 },
    { "\\TEXTURES\\MEM\\MS2B\\MSG44.PNG;1", 173673, 173680, 8 },
    { "\\TEXTURES\\SAME\\BACK.PNG;1", 173681, 173975, 295 },
    { "\\TEXTURES\\SAME\\T01_ALL.PNG;1", 173976, 174288, 313 },
    { "\\TEXTURES\\SAME\\TK01_STR.PNG;1", 174289, 174652, 364 },
    { "\\TEXTURES\\SAME\\TK02_REI.PNG;1", 174653, 175017, 365 },
    { "\\TEXTURES\\SAME\\WHITE.PNG;1", 175018, 175018, 1 },
    { "\\TEXTURES\\SAME\\RW_LOGO.PNG;1", 175019, 175038, 20 },
    { "\\STX\\BACK1.STX;1", 175039, 175211, 173 },
    { "\\STX\\BACK2.STX;1", 175212, 175370, 159 },
    { "\\STX\\BACK3.STX;1", 175371, 175506, 136 },
    { "\\STX\\CUP.STX;1", 175507, 175895, 389 },
    { "\\STX\\GAME.STX;1", 175896, 176239, 344 },
    { "\\STX\\JOUI.STX;1", 176240, 176387, 148 },
    { "\\STX\\LEADER.STX;1", 176388, 176469, 82 },
    { "\\STX\\SCORE.STX;1", 176470, 176504, 35 },
    { "\\STX\\TOUR.STX;1", 176505, 176611, 107 },
    { "\\BALL.MRG;1", 176612, 177444, 833 },
    { "\\CHAR0.MRG;1", 177445, 178014, 570 },
    { "\\CHAR1.MRG;1", 178015, 178610, 596 },
    { "\\CHAR2.MRG;1", 178611, 179250, 640 },
    { "\\CHAR3.MRG;1", 179251, 179876, 626 },
    { "\\CHAR4.MRG;1", 179877, 180489, 613 },
    { "\\CHAR5.MRG;1", 180490, 181174, 685 },
    { "\\CHAR6.MRG;1", 181175, 181746, 572 },
    { "\\MOV\\GOLFSHU.PSS;1", 181747, 215235, 33489 },
    { "\\MOV\\GOLFOPEN.PSS;1", 215236, 232884, 17649 },
    { "\\MOV\\MIDAS.PSS;1", 232885, 235613, 2729 },
    { "\\CONTROL.PNG;1", 235614, 235618, 5 },
    { "\\DUMMY.BMP;1", 235619, 235619, 1 },
    { "\\ICON1.ICO;1", 235620, 235627, 8 },
    { "\\IOP\\IOPRP153.IMG;1", 235628, 235668, 41 },
    { "\\IOP\\CDVDFSV.IRX;1", 235669, 235677, 9 },
    { "\\IOP\\CDVDMAN.IRX;1", 235678, 235690, 13 },
    { "\\IOP\\CSLSTR.IRX;1", 235691, 235718, 28 },
    { "\\IOP\\CSLSYS.IRX;1", 235719, 235756, 38 },
    { "\\IOP\\ILINK.IRX;1", 235757, 235826, 70 },
    { "\\IOP\\ILSOCK.IRX;1", 235827, 235834, 8 },
    { "\\IOP\\LIBSD.IRX;1", 235835, 235847, 13 },
    { "\\IOP\\MCMAN.IRX;1", 235848, 235892, 45 },
    { "\\IOP\\MCSERV.IRX;1", 235893, 235896, 4 },
    { "\\IOP\\MODDELAY.IRX;1", 235897, 235898, 2 },
    { "\\IOP\\MODHSYN.IRX;1", 235899, 235928, 30 },
    { "\\IOP\\MODMIDI.IRX;1", 235929, 235939, 11 },
    { "\\IOP\\MODMONO.IRX;1", 235940, 235942, 3 },
    { "\\IOP\\MODMSIN.IRX;1", 235943, 235943, 1 },
    { "\\IOP\\MODSSYN.IRX;1", 235944, 235945, 2 },
    { "\\IOP\\MTAPMAN.IRX;1", 235946, 235951, 6 },
    { "\\IOP\\PADMAN.IRX;1", 235952, 235973, 22 },
    { "\\IOP\\RSPU2DRV.IRX;1", 235974, 236039, 66 },
    { "\\IOP\\SDRDRV.IRX;1", 236040, 236043, 4 },
    { "\\IOP\\SIO2MAN.IRX;1", 236044, 236047, 4 },
    { "\\IOP\\USBD.IRX;1", 236048, 236065, 18 },
    { "\\IOP\\ADPCM.IRX;1", 236066, 236089, 24 },
    { "\\IOP\\MEM2MB.IRX;1", 236090, 236090, 1 },
    { "\\IOP\\IOPRP243.IMG;1", 236091, 236214, 124 },
    { "\\IOP\\CSL.IRX;1", 236215, 236251, 37 },
    { "\\IOP\\MCXMAN.IRX;1", 236252, 236254, 3 },
    { "\\IOP\\MCXSERV.IRX;1", 236255, 236257, 3 },
    { "\\IOP\\MSIFRPC.IRX;1", 236258, 236261, 4 },
    { "\\IOP\\STREAM.IRX;1", 236262, 236308, 47 },
    { "\\SLES_510.55;1", 236309, 239082, 2774 },
    { "\\SYSTEM.CNF;1", 239083, 239083, 1 }
};
static void *read_buf[3] = { NULL };
static void *read_ptr[3] = { NULL };
static char **dummy_file_tbl = NULL;
// what magsys_CalcSum gives for these files
ChkSumInfo check_sum_tbl[] = {
    { "CONTROL.PNG", 0xC77C84EC },
    { "OPENING.MRG", 0xFAEAC12C },
    { "WHITE.PNG", 0x474E5089 },
    { "RW_LOGO.PNG", 0xAC42A72B },
    { "T01_ALL.PNG", 0xAE5D310B },
    { "DUMMY.BMP", 0x004E4D42 },
    { "GAME.STX", 0xCC190A20 },
    { "SCORE.STX", 0xDFC11395 },
    { "CUP.STX", 0x42BD5AFE },
    { "LEADER.STX", 0xD6D0DC44 },
    { "JOUI.STX", 0x4B6AAC2D },
    { "TOUR.STX", 0xA2066918 },
    { "BACK1.STX", 0x20AD8A20 },
    { "BALL.MRG", 0xFEA54EDE },
    { "CHAR0.MRG", 0x69D150D1 },
    { "CHAR1.MRG", 0x1F33F283 },
    { "CHAR2.MRG", 0x8DD2E1EA },
    { "CHAR3.MRG", 0xDA917F00 },
    { "CHAR4.MRG", 0xDC611325 },
    { "CHAR5.MRG", 0xB31CC84D },
    { "CHAR6.MRG", 0xDBCC424C },
    { "C1H0102.MRG", 0xD37427E0 },
    { "C1H0304.MRG", 0x70C0A9D4 },
    { "C1H0506.MRG", 0x2426DE46 },
    { "C1H0708.MRG", 0x18A97D9C },
    { "C1H0910.MRG", 0x5918AA16 },
    { "C1H1112.MRG", 0x75A81432 },
    { "C1H1314.MRG", 0x377920F5 },
    { "C1H1516.MRG", 0xCC644FC0 },
    { "C1H1718.MRG", 0x2670EC09 },
    { "C2H0102.MRG", 0x0CA5273D },
    { "C2H0304.MRG", 0xBEA5B84C },
    { "C2H0708.MRG", 0x6B31E9D4 },
    { "C2H0506.MRG", 0x641715B4 },
    { "C2H0910.MRG", 0xC849956C },
    { "C2H1112.MRG", 0x58F00A89 },
    { "C2H1314.MRG", 0x982F7EB7 },
    { "C2H1516.MRG", 0x92DA7479 },
    { "C2H1718.MRG", 0xD14E2EE3 },
    { "C3H0102.MRG", 0x8659EB1E },
    { "C3H0304.MRG", 0x9AD25907 },
    { "C3H0506.MRG", 0x65801F97 },
    { "C3H0708.MRG", 0x0D587999 },
    { "C3H0910.MRG", 0xE2005C8A },
    { "C3H1112.MRG", 0x3A4C0E01 },
    { "C3H1314.MRG", 0x958890B0 },
    { "C3H1516.MRG", 0xAFC1DFDF },
    { "C3H1718.MRG", 0x7FCEA0C6 },
    { "C1H1.MRG", 0x3574B0C8 },
    { "C1H2.MRG", 0x01AA9E60 },
    { "C1H3.MRG", 0xBFDA5822 },
    { "C1H4.MRG", 0xF0E6B032 },
    { "C1H5.MRG", 0x5972E6DD },
    { "C1H6.MRG", 0xC391DE69 },
    { "C1H7.MRG", 0x166D1F26 },
    { "C1H8.MRG", 0xF8B8130E },
    { "C1H9.MRG", 0x73BA1F1A },
    { "C1HA.MRG", 0x35B52411 },
    { "C1HB.MRG", 0x842F829B },
    { "C1HC.MRG", 0xA8A0A36A },
    { "C1HD.MRG", 0x060023C4 },
    { "C1HE.MRG", 0xC0A96ABB },
    { "C1HF.MRG", 0x0398B771 },
    { "C1HG.MRG", 0x68C5D2B5 },
    { "C1HH.MRG", 0xDE468067 },
    { "C1HI.MRG", 0x7C32412B },
    { "C2H1.MRG", 0xAA42C93B },
    { "C2H2.MRG", 0xAF2B6CEE },
    { "C2H3.MRG", 0xFB58D57B },
    { "C2H4.MRG", 0x1F9420BB },
    { "C2H5.MRG", 0x5BB63E18 },
    { "C2H6.MRG", 0xD0B61D81 },
    { "C2H7.MRG", 0x0F40FB24 },
    { "C2H8.MRG", 0x1B0F9757 },
    { "C2H9.MRG", 0xF0214801 },
    { "C2HA.MRG", 0x520E63E2 },
    { "C2HB.MRG", 0xD3F6F98A },
    { "C2HC.MRG", 0xDE43505C },
    { "C2HD.MRG", 0x32FA6118 },
    { "C2HE.MRG", 0xE851736C },
    { "C2HF.MRG", 0x994DF1E0 },
    { "C2HG.MRG", 0x6BED6EC8 },
    { "C2HH.MRG", 0xCA527EB3 },
    { "C2HI.MRG", 0xEB7A420F },
    { "C3H1.MRG", 0xC743AFB3 },
    { "C3H2.MRG", 0x40BC55EA },
    { "C3H3.MRG", 0x0EF111DC },
    { "C3H4.MRG", 0x181713F8 },
    { "C3H5.MRG", 0xD6E305A8 },
    { "C3H6.MRG", 0x153C5437 },
    { "C3H7.MRG", 0xDFB424E4 },
    { "C3H8.MRG", 0xEDCAF831 },
    { "C3H9.MRG", 0x4B318FDA },
    { "C3HA.MRG", 0x7D5A0F73 },
    { "C3HB.MRG", 0xC11CA08F },
    { "C3HC.MRG", 0xA69C749E },
    { "C3HD.MRG", 0xD98ACCDF },
    { "C3HE.MRG", 0x88DB9DB7 },
    { "C3HF.MRG", 0x3481BC40 },
    { "C3HG.MRG", 0x53A177B0 },
    { "C3HH.MRG", 0xA9F2F22F },
    { "C3HI.MRG", 0x9D5B9E25 },
    { "           ", 0 }
};
static RwFileFunctions org_file_functions;
static unsigned long read_size[3];
sceCdlFILE loading_fp;
sceCdRMode loading_cdr_mode;
void *loading_adr;
int loading_flag;
static char loading_fname[128];
static char dummy_fname[128];
static void *dummy_file_buf;
static void *dummy_read_ptr;
static char mrg_fname[128];
static void *mrg_file_buf;
static void *mrg_read_ptr;
static size_t mrg_read_size;
static int mrg_cmp_type;
static int mrg_ext_size;
static char *mrg_tmp_ext_buf_p;
static int mrg_tmp_ext_size;
static int mrg_read_cnt;
static char *mrg_read_top;
static char mrg_tmp_ext_buf[1024];
int file_exist;
unsigned int check_sum;
char make_sum_tbl[256][28];

/*
================
MAGSYS_InitFileSystem
================
*/
void MAGSYS_InitFileSystem(void)
{
    int i;

    dummy_file_tbl = NULL;
    dummy_file_buf = NULL;
    dummy_fname[0] = '\0';
    mrg_file_buf = NULL;
    mrg_fname[0] = '\0';
    mrg_read_ptr = NULL;
    for (i = 0; i < 3; i++) {
        read_buf[i] = NULL;
        read_ptr[i] = NULL;
    }
    loading_flag = 0;
}

/*
================
cdrom_Wait

Wastes a little time between questions to the drive
================
*/
void cdrom_Wait(int count)
{
    int i;

    for (i = 0; i < count; i++) {
        continue;    // guess: the line records show a statement here that left no code, but not which one
    }
}

/*
================
MAGSYS_ReadDummyFile

Loads the file that takes the place of every file in the dummy list. Returns -1 if it is missing
================
*/
int MAGSYS_ReadDummyFile(char *fname)
{
    strcpy(dummy_fname, fname);
    dummy_file_buf = MAGSYS_LoadFileHeapSize(dummy_fname, 128);
    return !dummy_file_buf ? -1 : 0;
}

/*
================
MAGSYS_ReleaseDummyFile

Nobody calls it. This, MAGSYS_SetDummyFileList and MAGSYS_SetMrgFileAdr should return an int, but have no return statement
================
*/
int MAGSYS_ReleaseDummyFile(void)
{
    MEM_Free(dummy_file_buf);
    dummy_file_buf = NULL;
    dummy_fname[0] = '\0';
    dummy_read_ptr = NULL;
}

/*
================
MAGSYS_SetDummyFileList
================
*/
int MAGSYS_SetDummyFileList(char **list)
{
    dummy_file_tbl = list;
}

/*
================
MAGSYS_IsDummyFile

Looks fname up in the dummy list, which ends with an empty name. Case and the direction of slashes don't count
================
*/
int MAGSYS_IsDummyFile(RwChar *fname)
{
    int i;
    int j;
    char *tbl;

    if (dummy_file_tbl) {
        for (i = 0;; i++) {
            tbl = dummy_file_tbl[i];
            if (*tbl == '\0') {
                return 0;
            }
            for (j = 0; j < strlen(fname); j++) {
                if ((tbl[j] == '\\' && fname[j] == '/') || (tbl[j] == '/' && fname[j] == '\\')) {
                    continue;
                }

                if (toupper(tbl[j]) != toupper(fname[j])) {
                    break;
                }
            }
            if (j == strlen(fname)) {
                return 1;
            }
        }
    }
    return 0;
}

/*
================
MAGSYS_ReadMrgFile

Loads a merge file of at most size bytes into memory of its own. Returns -1 if it is missing
================
*/
int MAGSYS_ReadMrgFile(char *fname, int size)
{
    strcpy(mrg_fname, fname);
    mrg_file_buf = MAGSYS_LoadFileHeapSize(mrg_fname, size);
    return !mrg_file_buf ? -1 : 0;
}

/*
================
MAGSYS_ReadMrgFile2

Loads a merge file into buf. size isn't used. Nobody calls it
================
*/
int MAGSYS_ReadMrgFile2(char *fname, void *buf, int size)
{
    strcpy(mrg_fname, fname);
    if (MAGSYS_LoadFile(mrg_fname, buf, 1) <= 0) {
        mrg_file_buf = NULL;
        return -1;
    } else {
        mrg_file_buf = buf;
        return 0;
    }
}

/*
================
MAGSYS_SetMrgFileAdr

Sets a merge file that is in memory already
================
*/
int MAGSYS_SetMrgFileAdr(void *buf)
{
    mrg_file_buf = buf;
}

/*
================
MAGSYS_ReleaseMrgFile
================
*/
int MAGSYS_ReleaseMrgFile(void)
{
    MEM_Free(mrg_file_buf);
    return MAGSYS_ReleaseMrgFile2();
}

/*
================
MAGSYS_ReleaseMrgFile2

Like MAGSYS_ReleaseMrgFile, but leaves the memory to the caller
BUG: returns a value that was never set
================
*/
int MAGSYS_ReleaseMrgFile2(void)
{
    int res;

    mrg_file_buf = NULL;
    mrg_fname[0] = '\0';
    return res;
}

/*
================
MAGSYS_GetMrgFileIdx

Finds a file in the merge file by its name without folders; case doesn't count. Returns -1 if it isn't there
================
*/
int MAGSYS_GetMrgFileIdx(RwChar *fname)
{
    int i;
    int j;
    int e1;
    int e2;
    char *tbl;

    if (mrg_file_buf) {
        for (i = j = 0; fname[i]; i++) {
            if (fname[i] == '/' || fname[i] == '\\') {
                j = i + 1;
            }
        }
        fname = &fname[j];
        tbl = (char *) UTL_Unpak(mrg_file_buf, 0);
        for (i = 0;; i++) {
            if (*tbl == '_') {
                return -1;
            }

            // j ends as the length of the name if it is the same, and as 0 if not
            for (j = 0;; j++) {
                e1 = e2 = 0;
                if (tbl[j] == '\r' || tbl[j] == '\n') {
                    e1 = 1;
                }
                if (fname[j] == '\0') {
                    e2 = 1;
                }
                if (e1 || e2) {
                    if (!e1 || !e2) {
                        j = 0;
                    }
                    break;
                } else if (toupper(tbl[j]) != toupper(fname[j])) {
                    j = 0;
                    break;
                }
            }
            if (j > 0) {
                return i;
            }
            while (*tbl != '\r' && *tbl != '\n') {
                tbl++;
            }
            while (*tbl == '\r' || *tbl == '\n') {
                tbl++;
            }
        }
    }
    return -1;
}

/*
================
MAGSYS_GetMrgFileAdr

Returns where a file of the merge file starts, or NULL
================
*/
void *MAGSYS_GetMrgFileAdr(RwChar *fname)
{
    int idx;

    idx = MAGSYS_GetMrgFileIdx(fname);
    if (idx < 0) {
        return NULL;
    }
    return UTL_Unpak(mrg_file_buf, idx + 1);
}

/*
================
magsys_CalcSum

Adds up the first word of each sector and the last byte of the last one
================
*/
unsigned int magsys_CalcSum(void *adr, int size)
{
    unsigned int *p;
    unsigned int sum;
    int i;

    size = (size + 2047) / 2048 * 2048;
    p = adr;
    sum = 0;
    for (i = 0; i < size; i += 2048) {
        sum += *p;
        p += 2048 / sizeof(*p);
    }
    sum += ((u_char *) adr)[size - 1];

    return sum;
}

/*
================
magsys_GetSum

Looks a file's sum up in check_sum_tbl, by its name without folders. Returns 0 if it isn't there
================
*/
unsigned int magsys_GetSum(RwChar *fname)
{
    int i;
    int j;
    ChkSumInfo *tbl;

    for (i = j = 0; fname[i]; i++) {
        if (fname[i] == '/' || fname[i] == '\\') {
            j = i + 1;
        }
    }
    fname = &fname[j];
    tbl = check_sum_tbl;

    for (i = 0;; i++, tbl++) {
        if (tbl->sum == 0) {
            return 0;
        }
        for (j = 0; j < strlen(fname); j++) {
            if ((tbl->fname[j] == '\\' && fname[j] == '/') || (tbl->fname[j] == '/' && fname[j] == '\\')) {
                continue;
            }

            if (toupper(tbl->fname[j]) != toupper(fname[j])) {
                break;
            }
        }
        if (j == strlen(fname) || (tbl->fname[j] == '\0' && fname[j] == ';')) {
            return tbl->sum;
        }
    }
}

/*
================
magsys_SearchSectorTbl

Looks a file's place on the disc up in mapFile. Leaves dst alone if it isn't there
================
*/
void magsys_SearchSectorTbl(sceCdlFILE *dst, char *fname)
{
    int i;
    int n;

    n = MAP_FILE_NUM;
    for (i = 0; i < n; i++) {
        if (!strcmp(mapFile[i].pszFileName, fname)) {
            dst->lsn = mapFile[i].ulStartSector;
            dst->size = mapFile[i].ulSectorLength * 2048;
        }
    }
}

/*
================
MAGSYS_ConvCdFname

Turns fname into the form that the disc needs: backslashes, upper case, and a backslash after "cdrom0:". With flag 1 or 2, the
version number is added at the end, and with 2, "cdrom0:" is cut off
================
*/
void MAGSYS_ConvCdFname(char *fname, int flag)
{
    int i;
    int j;

    for (i = 0; fname[i]; i++) {
        if (fname[i] == ':') {
            break;
        }
    }
    if (!fname[i]) {
        i = 0;
    }
    for (; fname[i]; i++) {
        if (fname[i] == '/') {
            fname[i] = '\\';
        } else {
            fname[i] = toupper(fname[i]);
        }
    }
    if (!strncmp(fname, "cdrom0:", 7) && fname[7] != '\\') {
        for (i = strlen(fname); i >= 7; i--) {
            fname[i + 1] = fname[i];
        }
        fname[7] = '\\';
    }
    if (flag) {
        if (fname[strlen(fname) - 2] != ';') {
            strcat(fname, ";1");
        }
        if (flag == 2 && !strncmp(fname, "cdrom0:", 7)) {
            j = strlen(fname);
            for (i = 7; i <= j; i++) {
                fname[i - 7] = fname[i];
            }
        }
    }
}

/*
================
MAGSYS_AddFilePath
================
*/
void MAGSYS_AddFilePath(char *outfile, char *filename)
{
    strcpy(outfile, "cdrom0:/");
    strcat(outfile, filename);
    MAGSYS_ConvCdFname(outfile, 0);
}

/*
================
MAGSYS_LoadFile

Loads a file to adr, which must have room for whole sectors of 2048 bytes. If mode is 0, a file from the disc is still being read on
return: see MAGSYS_IsLoadFileEnd. Returns the size, rounded up to sectors for a file from the disc, or 0 if there is no such file
================
*/
int MAGSYS_LoadFile(char *fname, void *adr, int mode)
{
    char tmp[128];
    u_int sectors;
    u_int size;
    int fd;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int ret;
    int i;
    int j;
    int k;    // unused as well

    if (MAGSYS_IsDummyFile(fname)) {
        if (dummy_file_buf) {
            memcpy(adr, dummy_file_buf, 128);
            return 128;
        }
        return 0;
    }
    i = MAGSYS_GetMrgFileIdx(fname);
    if (i >= 0) {
        printf("- - - - MAGSYS_LoadFile as MrgFile(fname:%s) + + + +\n", fname);

        if (mrg_read_ptr) {
            while (1) {
            }
        }
        mrg_read_top = mrg_read_ptr = UTL_Unpak(mrg_file_buf, i + 1);
        mrg_read_size = ((size_t *) mrg_read_ptr)[-4];
        mrg_ext_size = mrg_tmp_ext_size = 0;
        mrg_read_cnt = 0;
        if (!strncmp(mrg_read_ptr, "CMPR", 4)) {
            mrg_cmp_type = 1;
            mrg_read_ptr = (char *) mrg_read_ptr + 4;
            size = magsys_DecordCmpRun(adr, -1);
        } else if (!strncmp(mrg_read_ptr, "CMP3", 4)) {
            mrg_cmp_type = 2;
            mrg_read_ptr = (char *) mrg_read_ptr + 4;
            size = magsys_DecordCmpRun(adr, -1);
        } else {
            memcpy(adr, mrg_read_ptr, mrg_read_size);
            size = mrg_read_size;
        }
        mrg_read_ptr = NULL;
        return size;
    }

    while (!MAGSYS_IsLoadFileEnd()) {
    }

    if (!strncmp(fname, "cdrom0:", 7)) {
        strcpy(tmp, &fname[7]);
    } else {
        strcpy(tmp, fname);
    }
    MAGSYS_ConvCdFname(tmp, 1);

    printf("+ + + + MAGSYS_LoadFile(fname:%s) + + + +\n", tmp);

    loading_cdr_mode.trycount = 0;
    loading_cdr_mode.spindlctrl = 1;
    loading_cdr_mode.datapattern = 0;
    loading_fp.size = 0;

    magsys_SearchSectorTbl(&loading_fp, tmp);

    if (loading_fp.size == 0) {
        for (j = 0; j < 3; j++) {
            do {
                ret = sceCdDiskReady(0);
                cdrom_Wait(10000);
            } while (ret != 2);    // 2: the drive is ready

            printf("Search Filename: %s\n", tmp);

            ret = sceCdSearchFile(&loading_fp, tmp);
            if (ret) {
                break;
            }
        }
        if (!ret) {
            printf("file '%s' could not open in MAGSYS_LoadFile.(ret=%d)\n", tmp, ret);
            return 0;
        }
    }
    loading_adr = adr;
    strcpy(loading_fname, tmp);
    magsys_LoadFileStart();
    sectors = (loading_fp.size + 2047) / 2048;
    if (mode) {
        while (!MAGSYS_IsLoadFileEnd()) {
            cdrom_Wait(100000);
        }
    }
    size = sectors * 2048;

    return size;
}

/*
================
magsys_LoadFileStart

Starts reading loading_fp to loading_adr. The last byte is set to 0x99 first, to see later whether it was read
================
*/
void magsys_LoadFileStart(void)
{
    int sectors;
    int ret;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it

    sectors = (loading_fp.size + 2047) / 2048;
    ((u_char *) loading_adr)[sectors * 2048 - 1] = 0x99;

    do {
        do {
            ret = sceCdDiskReady(0);
            cdrom_Wait(10000);
        } while (ret != 2);    // 2: the drive is ready
        ret = sceCdRead(loading_fp.lsn, sectors, loading_adr, &loading_cdr_mode);
    } while (!ret);
    loading_flag = 1;
}

/*
================
MAGSYS_IsLoadFileEnd

Returns 1 when no file is being read any more. Starts again after an error, if the last byte is still 0x99, or if the sum is wrong
================
*/
int MAGSYS_IsLoadFileEnd(void)
{
    int sectors;
    int err;
    unsigned int calc_sum;

    if (!loading_flag) {
        return 1;
    }
    if (!sceCdSync(1)) {
        err = sceCdGetError();
        if (err == 0) {
            sectors = (loading_fp.size + 2047) / 2048;
            if (((u_char *) loading_adr)[0] == 0x99) {
                printf("noting...\n");
            }
            if (((u_char *) loading_adr)[sectors * 2048 - 1] != 0x99) {
                check_sum = magsys_GetSum(loading_fname);

                calc_sum = magsys_CalcSum(loading_adr, loading_fp.size);
                if (check_sum == 0 || check_sum == calc_sum) {
                    loading_flag = 0;
                    printf("\n\n)))))))) Sum = 0x%0x\n\n", check_sum);
                    printf("load end...\n");
                    return 1;
                }
                printf("\n\n!!!!!!!! Error Sum = 0x%0x, 0x%0x\n\n", check_sum, calc_sum);
            } else {
                printf("GET)check adr = %x\n", (u_int) loading_adr + sectors * 2048 - 1);
            }
        } else {
            printf("get error = %d\n", err);
        }

        loading_flag = 0;
        magsys_LoadFileStart();
        printf("retry...\n");
    } else {
        cdrom_Wait(10000);
    }
    return 0;
}

/*
================
MAGSYS_LoadFileHeapSize

Loads a file of at most size bytes into memory of its own, which then shrinks to the file's size. Returns NULL if there is no
such file
================
*/
void *MAGSYS_LoadFileHeapSize(char *filename, int size)
{
    void *fptr;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int read_size;
    void *p;

    p = MEM_Alloc(-1, MAGSYS_MEMTYPE_CD_HEAP, (size + 2047) & ~2047);
    read_size = MAGSYS_LoadFile(filename, p, 1);
    if (read_size <= 0) {
        printf("file '%s' read error.\n", filename);
        MEM_Free(p);
        return NULL;
    }
    MEM_ReAlloc(p, read_size);

    return p;
}

/*
================
MAGSYS_LoadIrx

Loads and starts a module of the IOP from the folder iop
================
*/
int MAGSYS_LoadIrx(char *fname)
{
    char tmp_fname[128];

    strcpy(tmp_fname, "cdrom0:/iop/");

    strcat(tmp_fname, fname);
    MAGSYS_ConvCdFname(tmp_fname, 1);
    return sceSifLoadModule(tmp_fname, 0, NULL);
}

/*
================
Cdrom_LoadIrx

The name and the parameters that the sound library uses
================
*/
int Cdrom_LoadIrx(char *fname, int dummy1, void *dummy2)
{
    return MAGSYS_LoadIrx(fname);
}

/*
================
MAGSYS_RwStreamOpen
================
*/
RwStream *MAGSYS_RwStreamOpen(RwStreamType type, RwStreamAccessType accessType, void *data)
{
    return RwStreamOpen(type, accessType, data);
}

/*
================
MAGSYS_RwStreamClose
================
*/
RwBool MAGSYS_RwStreamClose(RwStream *stream, void *data)
{
    return RwStreamClose(stream, data);
}

/*
================
MAGSYS_Fexist

name starts with a device of 7 characters, such as "cdrom0:"
BUG: a file that isn't in mapFile leaves fp.size as it was in memory, so the answer for it is a matter of luck
================
*/
RwBool MAGSYS_Fexist(RwChar *name)
{
    char tmp[128];
    sceCdlFILE fp;
    int ret;    // unused in the original as well. The Japanese release uses it in code behind the last return
    int i;    // unused as well

    if (MAGSYS_IsDummyFile(name)) {
        return TRUE;
    } else if (MAGSYS_GetMrgFileIdx(name) >= 0) {
        return TRUE;
    }

    strcpy(tmp, &name[7]);
    MAGSYS_ConvCdFname(tmp, 1);

    magsys_SearchSectorTbl(&fp, tmp);
    if (fp.size == 0) {
        return FALSE;
    }
    return TRUE;
}

/*
================
MAGSYS_Fopen

Reads the whole file into memory, unless it is in memory already. Returns a number instead of a pointer: 0x7FFF for the dummy
file, 0x7FFD less the index for a file of the merge file, and 1 to 3 for a file from the disc. Returns NULL if there is no
such file, and stops the program if three files are open or the file's sum is wrong
================
*/
void *MAGSYS_Fopen(RwChar *name, RwChar *access)
{
    char tmp[128];
    char tmp2[128];    // unused in the original as well: the debug info lists it and the stack frame has room for it
    sceCdlFILE fp;
    sceCdRMode mode;
    u_int sectors;
    int ret;
    int fid;
    int rfd;    // unused as well
    int err;
    int i;
    int j;
    int k;    // unused as well
    int mt;
    unsigned int check_sum;
    unsigned int calc_sum;

    if (read_buf[0] && read_buf[1] && read_buf[2]) {
        printf("### file not closed open error ###\n");
        while (1) {
        }
    }
    if (MAGSYS_IsDummyFile(name)) {
        if (dummy_file_buf) {
            dummy_read_ptr = dummy_file_buf;
            return (void *) 0x7FFF;
        }
        return NULL;
    }
    i = MAGSYS_GetMrgFileIdx(name);
    if (i >= 0) {
        printf("- - - - RwFopen as MrgFile(fname:%s acss:%s) + + + +\n", name, access);

        if (mrg_read_ptr) {
            while (1) {
            }
        }
        mrg_read_ptr = UTL_Unpak(mrg_file_buf, i + 1);
        mrg_read_size = ((size_t *) mrg_read_ptr)[-4];
        if (!strncmp(mrg_read_ptr, "CMPR", 4)) {
            mrg_cmp_type = 1;
            mrg_read_ptr = (char *) mrg_read_ptr + 4;
        } else if (!strncmp(mrg_read_ptr, "CMP3", 4)) {
            mrg_cmp_type = 2;
            mrg_read_ptr = (char *) mrg_read_ptr + 4;
        } else {
            mrg_cmp_type = 0;
        }
        mrg_ext_size = mrg_tmp_ext_size = 0;
        mrg_read_top = mrg_read_ptr;
        mrg_read_cnt = 0;
        return (void *) (0x7FFD - i);
    }

    for (fid = 0; fid < 3; fid++) {
        if (!read_buf[fid]) {
            break;
        }
    }

    strcpy(tmp, &name[7]);
    MAGSYS_ConvCdFname(tmp, 1);

    printf("+ + + + RwFopen(fname:%s acss:%s) + + + +\n", tmp, access);

    mode.trycount = 0;
    mode.spindlctrl = 1;
    mode.datapattern = 0;
    fp.size = 0;

    magsys_SearchSectorTbl(&fp, tmp);

    if (fp.size == 0) {
        for (j = 0; j < 3; j++) {
            do {
                ret = sceCdDiskReady(0);
                cdrom_Wait(10000);
            } while (ret != 2);    // 2: the drive is ready

            printf("Search Filename: %s\n", tmp);

            ret = sceCdSearchFile(&fp, tmp);
            if (ret) {
                break;
            }
        }
        if (!ret) {
            printf("file '%s' could not open.(ret=%d)\n", tmp, ret);
            return NULL;
        }
    }
    sectors = (fp.size + 2047) / 2048;
    mt = MEM_SetType2(MAGSYS_MEMTYPE_CD);
    read_size[fid] = sectors * 2048;
    read_buf[fid] = MEM_Alloc(-1, -1, read_size[fid]);
    MEM_SetType2(mt);
    if (!read_buf[fid]) {
        printf("### malloc error ###\n");
        while (1) {
        }
    }
    printf("fread malloc = %x\n", sectors * 2048);

    do {
        do {
            ((u_char *) read_buf[fid])[sectors * 2048 - 1] = 0x99;

            do {
                do {
                    ret = sceCdDiskReady(0);
                    cdrom_Wait(10000);
                } while (ret != 2);    // 2: the drive is ready
                ret = sceCdRead(fp.lsn, (fp.size + 2047) / 2048, read_buf[fid], &mode);
            } while (!ret);
            ret = sceCdSync(0);
            err = sceCdGetError();
        } while (err);
    } while (((u_char *) read_buf[fid])[sectors * 2048 - 1] == 0x99);
    check_sum = magsys_GetSum(tmp);

    // the jumps are the original's: they have lines of their own, which empty arms and an else don't give. The label's name is ours
    if (check_sum == 0) {
        goto sum_ok;
    }
    calc_sum = magsys_CalcSum(read_buf[fid], fp.size);
    if (check_sum == calc_sum) {
        goto sum_ok;
    }
    while (1) {
    }

sum_ok:
    read_ptr[fid] = read_buf[fid];

    return (void *) (fid + 1);
}

/*
================
MAGSYS_Fclose
================
*/
int MAGSYS_Fclose(void *fptr)
{
    int fid;

    fid = (int) fptr - 1;

    if (fid == 0x7FFE) {
        return 0;
    }

    printf("\n");

    if (fid >= 0x7000) {
        mrg_read_ptr = NULL;
        return 0;
    } else if (fid >= 3) {
        return sceClose(fid - 3);
    }
    MEM_Free(read_buf[fid]);
    read_buf[fid] = NULL;

    return 0;
}

/*
================
MAGSYS_Fread

Returns the number of bytes, not of items
================
*/
size_t MAGSYS_Fread(void *adr, size_t size, size_t count, void *fptr)
{
    int fid;
    int cnt;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int d;    // unused as well
    size_t s;
    size_t s2;    // unused as well
    size_t s3;    // unused as well
    size_t total;
    u_long128 *top;

    s = size * count;
    fid = (int) fptr - 1;
    if (fid == 0x7FFE) {
        memcpy(adr, dummy_read_ptr, s);
        dummy_read_ptr = (char *) dummy_read_ptr + s;
    } else {
        if (fid >= 0x7000) {
            printf("R");

            if (mrg_cmp_type == 0) {
                // BUG: the number of bytes read is compared with the address of the file's end, so reading past it is never
                // noticed
                top = (u_long128 *) mrg_read_top;
                total = ((size_t *) top)[-4];
                if (mrg_ext_size + s > (u_int) top + total) {
                    s = (u_int) top + total - mrg_ext_size;
                }
                if ((int) adr < 0 || (int) adr > 0x10000000) {
                    printf("memcpy <%x, %x, %d>\n", adr, mrg_read_ptr, s);
                    while (1) {
                    }
                }
                memcpy(adr, mrg_read_ptr, s);
                mrg_read_ptr = (char *) mrg_read_ptr + s;
                mrg_ext_size += s;
            } else {
                s = magsys_DecordCmpRun(adr, s);
            }
        } else {
            if (!read_buf[fid]) {
                return -1;
            }

            printf("r");

            if ((u_int) read_ptr[fid] + s > (u_int) read_buf[fid] + read_size[fid]) {
                s = (u_int) read_buf[fid] + read_size[fid] - (u_int) read_ptr[fid];
            }
            memcpy(adr, read_ptr[fid], s);
            read_ptr[fid] = (char *) read_ptr[fid] + s;
        }
    }
    return s;
}

/*
================
MAGSYS_Fwrite

guess: for files opened with sceOpen, numbered from 4. MAGSYS_Fopen doesn't open any in this release
================
*/
size_t MAGSYS_Fwrite(void *adr, size_t size, size_t count, void *fptr)
{
    int fid;
    size_t s;

    fid = (int) fptr - 1;
    if (fid < 3) {
        return -1;
    }
    fid -= 3;
    s = size * count;
    return sceWrite(fid, adr, s);
}

/*
================
MAGSYS_Fgets
================
*/
RwChar *MAGSYS_Fgets(RwChar *bufer, int maxLen, void *fptr)
{
    printf("+ + + + RwFgets(buf:0x%08x maxlen:%d fp:0x%08x) + + + +\n", bufer, maxLen, fptr);

    return org_file_functions.rwfgets(bufer, maxLen, fptr);
}

/*
================
MAGSYS_Fputs
================
*/
int MAGSYS_Fputs(RwChar *bufer, void *fptr)
{
    printf("+ + + + RwFputs(buf:0x%08x fp:0x%08x) + + + +\n", bufer, fptr);

    return org_file_functions.rwfputs(bufer, fptr);
}

/*
================
MAGSYS_Feof

BUG: a file of the merge file that isn't packed never ends: the address of its end is compared with the number of bytes read. At the
end of a packed one, read_ptr and read_buf are read far outside the arrays, because fid is no index for them
================
*/
int MAGSYS_Feof(void *fptr)
{
    int fid;
    int total;
    u_long128 *top;

    fid = (int) fptr - 1;
    if (fid >= 0x7000) {
        if (mrg_cmp_type == 0) {
            top = UTL_Unpak(mrg_file_buf, 0x7FFD - fid);
            total = ((int *) top)[-4];
            if ((u_int) top + total > mrg_ext_size) {
                return 0;
            }
        } else {
            if (*(char *) mrg_read_ptr) {
                return 0;
            }
        }
    } else if (fid == 0x7FFE) {
        return 1;
    }
    if ((u_int) read_ptr[fid] >= (u_int) read_buf[fid] + read_size[fid]) {
        return 1;
    }
    return 0;
}

/*
================
MAGSYS_Fseek

origin is 0 for the start, 1 for the current place and 2 for the end. Returns 1 if it can't seek
================
*/
int MAGSYS_Fseek(void *fptr, long offset, int origin)
{
    int fid;
    u_long128 *top;
    size_t total;

    fid = (int) fptr - 1;
    if (fid == 0x7FFE) {
        if (origin == 0) {
            dummy_read_ptr = (char *) dummy_file_buf + offset;
        } else if (origin == 1) {
            dummy_read_ptr = (char *) dummy_read_ptr + offset;
        } else if (origin == 2) {
            return 1;
        }
    } else if (fid >= 0x7000) {
        if (mrg_cmp_type == 0) {
            top = (u_long128 *) mrg_read_top;
            total = ((size_t *) top)[-4];
            if (origin == 0) {
                mrg_read_ptr = mrg_read_top + offset;
                mrg_ext_size = offset;
            } else if (origin == 1) {
                mrg_read_ptr = (char *) mrg_read_ptr + offset;
                mrg_ext_size += offset;
            } else if (origin == 2) {
                mrg_read_ptr = mrg_read_top + total + offset;
                mrg_ext_size = total + offset;
            }
        } else {
            return 1;
        }
    } else {
        if (origin == 0) {
            read_ptr[fid] = (char *) read_buf[fid] + offset;
        } else if (origin == 1) {
            read_ptr[fid] = (char *) read_ptr[fid] + offset;
        } else if (origin == 2) {
            read_ptr[fid] = (char *) read_buf[fid] + read_size[fid] + offset;
        }
    }
    return 0;
}

/*
================
MAGSYS_Fflush

Does nothing
================
*/
int MAGSYS_Fflush(void *fptr)
{
    printf("+ + + + RwFflush(fp:0x%08x) + + + +\n", fptr);

    return 0;
}

/*
================
MAGSYS_RwChgFileInterface

Has RenderWare read its files through the functions above
================
*/
void MAGSYS_RwChgFileInterface(RwFileFunctions *p)
{
    if (!p) {
        printf("++++++ No File interface ++++++\n");
        return;
    }

    org_file_functions = *p;
    p->rwfexist = MAGSYS_Fexist;
    p->rwfopen = MAGSYS_Fopen;
    p->rwfclose = MAGSYS_Fclose;
    p->rwfread = MAGSYS_Fread;
    p->rwfwrite = MAGSYS_Fwrite;
    p->rwfgets = MAGSYS_Fgets;
    p->rwfputs = MAGSYS_Fputs;
    p->rwfeof = MAGSYS_Feof;
    p->rwfseek = MAGSYS_Fseek;
    p->rwfflush = MAGSYS_Fflush;
    dummy_file_tbl = NULL;
    file_exist = 0;
}

/*
================
MAGSYS_FileExist

Nobody calls it, and nobody reads file_exist
================
*/
void MAGSYS_FileExist(int flag)
{
    file_exist = flag;
}

/*
================
magsys_DecordCmpRun

Unpacks the next s bytes at mrg_read_ptr to adr, or all of them if s is negative. What a count leaves over is kept in
mrg_tmp_ext_buf for the next call. Returns the number of bytes
================
*/
int magsys_DecordCmpRun(void *adr, int s)
{
    int s2;
    int s3;
    int cnt;
    int d;

    if (s < 0) {
        s = 0x10000000;
    }
    s2 = s;

    if (mrg_tmp_ext_size > 0) {
        s3 = s2 > mrg_tmp_ext_size ? mrg_tmp_ext_size : s2;
        memcpy(adr, mrg_tmp_ext_buf_p, s3);
        adr = (char *) adr + s3;
        s2 -= s3;
        mrg_tmp_ext_size -= s3;
        mrg_tmp_ext_buf_p += s3;
    }
    if (s2 > 0) {
        if (mrg_cmp_type == 1) {
            do {
                cnt = *(char *) mrg_read_ptr;
                if (cnt == 0) {
                    s -= s2;
                    break;
                } else if (cnt > 0) {
                    mrg_read_ptr = (char *) mrg_read_ptr + 1;
                    if (s2 < cnt) {
                        memcpy(adr, mrg_read_ptr, s2);

                        mrg_tmp_ext_size = cnt - s2;
                        memcpy(mrg_tmp_ext_buf, (char *) mrg_read_ptr + s2, mrg_tmp_ext_size);
                        mrg_tmp_ext_buf_p = mrg_tmp_ext_buf;
                        adr = (char *) adr + s2;
                        s2 = 0;
                    } else {
                        memcpy(adr, mrg_read_ptr, cnt);
                        adr = (char *) adr + cnt;
                        s2 -= cnt;
                    }
                    mrg_read_ptr = (char *) mrg_read_ptr + cnt;
                } else if (cnt < 0) {
                    cnt *= -1;
                    mrg_read_ptr = (char *) mrg_read_ptr + 1;
                    d = *(char *) mrg_read_ptr;
                    mrg_read_ptr = (char *) mrg_read_ptr + 1;
                    s3 = cnt > s2 ? s2 : cnt;
                    memset(adr, d, s3);
                    adr = (char *) adr + s3;

                    // BUG: mrg_tmp_ext_size isn't set, so the next call doesn't know of these bytes
                    if (cnt > s2) {
                        mrg_tmp_ext_buf_p = mrg_tmp_ext_buf;
                        memset(mrg_tmp_ext_buf, d, cnt - s2);
                    }
                    s2 -= s3;
                }
            } while (s2 > 0);
        } else if (mrg_cmp_type == 2) {
            do {
                cnt = *(char *) mrg_read_ptr;
                if (cnt == 0) {
                    s -= s2;
                    break;
                } else if (cnt > 0) {
                    mrg_read_ptr = (char *) mrg_read_ptr + 1;
                    if (s2 < cnt) {
                        memcpy(adr, mrg_read_ptr, s2);

                        mrg_tmp_ext_size = cnt - s2;
                        memcpy(mrg_tmp_ext_buf, (char *) mrg_read_ptr + s2, mrg_tmp_ext_size);
                        mrg_tmp_ext_buf_p = mrg_tmp_ext_buf;
                        adr = (char *) adr + s2;
                        s2 = 0;
                    } else {
                        memcpy(adr, mrg_read_ptr, cnt);
                        adr = (char *) adr + cnt;
                        s2 -= cnt;
                    }
                    mrg_read_ptr = (char *) mrg_read_ptr + cnt;
                } else if (cnt < 0) {
                    cnt *= -1;
                    mrg_read_ptr = (char *) mrg_read_ptr + 1;
                    d = ((u_char *) mrg_read_ptr)[0] | (((u_char *) mrg_read_ptr)[1] << 8) |
                        (((u_char *) mrg_read_ptr)[2] << 16);
                    mrg_read_ptr = (char *) mrg_read_ptr + 3;
                    for (; cnt > 0 && s2 > 0; cnt--) {
                        if (s2 < 3) {
                            if (s2 == 1) {
                                *(char *) adr = d & 0xFF;
                                adr = (char *) adr + 1;
                                mrg_tmp_ext_buf[0] = (d >> 8) & 0xFF;
                                mrg_tmp_ext_buf[1] = (d >> 16) & 0xFF;
                                s2 = 0;
                                mrg_tmp_ext_size = 2;
                            } else if (s2 == 2) {
                                *(char *) adr = d & 0xFF;
                                adr = (char *) adr + 1;
                                *(char *) adr = (d >> 8) & 0xFF;
                                adr = (char *) adr + 1;
                                mrg_tmp_ext_buf[0] = (d >> 16) & 0xFF;
                                s2 = 0;
                                mrg_tmp_ext_size = 1;
                            }
                        } else {
                            ((char *) adr)[0] = d & 0xFF;
                            ((char *) adr)[1] = (d >> 8) & 0xFF;
                            ((char *) adr)[2] = (d >> 16) & 0xFF;
                            adr = (char *) adr + 3;
                            s2 -= 3;
                        }
                    }

                    mrg_tmp_ext_buf_p = mrg_tmp_ext_buf;
                    for (; cnt > 0; cnt--) {
                        mrg_tmp_ext_buf_p[mrg_tmp_ext_size] = d & 0xFF;
                        mrg_tmp_ext_buf_p[mrg_tmp_ext_size + 1] = (d >> 8) & 0xFF;
                        mrg_tmp_ext_buf_p[mrg_tmp_ext_size + 2] = (d >> 16) & 0xFF;
                        mrg_tmp_ext_size += 3;
                    }
                }
            } while (s2 > 0);
        }
    }
    return s;
}
