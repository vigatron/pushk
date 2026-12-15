#pragma once

#include <limits>

#include "vhfsys.hpp"
#include "vhfile.hpp"
#include "vhplatform.hpp"

#include "structs/structinparams.hpp"
#include "structs/structfileheader.hpp"

#include "vhpushk2/vhpack81track/vhpack81track.hpp"
#include "vhpack81inbitstream/vhpack81inbitstream.hpp"

#include "keys/pack81keysdb.hpp"

// Определён в vhpushk2/vhpack81operator/vhpack81operator.hpp
enum OperatorID : uint8_t;

/// @brief Restores/decompresses data packed with PUSHK v81 format
class VHPack81Restore
{
public:

    enum enErr {
        verrWrongHeader = 0,
        verrUnsupportedVersion,
        verrInvalidDataType,
        verrCrcMismatch,
        verrInvalidBlockSizes,
        verrUnpackPipelinedArrays,
        verrSerializedTracksMismatch,
        verrInvalidTrackId,
        verrPipelineStageFailed,
        verrInDevelopment,
        verrGKeyList,          ///< 5010, зарезервирован: коды GKeys пробрасываются напрямую
        verrUndefined,
        verrGKeysTruncated,
        verrGKeysEntry,
        verrTcodeStream,       ///< 5014 TCode: длина/форма/дерево невалидны
        verrLocalIdx,          ///< 5015 индекс ключа в local idx вне tblgkeys
        verrHuffStream,        ///< 5016 Huffman-поток: переполнение/размер блока/пустой поток
        verrRDropStream,       ///< 5017 RDrop-стадия: пустые треки/таблица, ошибка merge-утилиты
        verrMoveStream,        ///< 5018 Move-стадия: пустой трек/папка, ошибка inverse-утилиты
        verrBf16Stream,        ///< 5019 BF16-стадия: пустой трек e8/sm8, несовпадение их размеров
        verrRestoredFile       ///< 5020 сборка `-dstfile`: пустой путь/массив, размер != hdr.fsize, ошибка записи
    };

    VHPack81Restore() = default;
    ~VHPack81Restore() = default;

    /// @brief Unpacks the source file according to parameters
    /// @param params Input parameters (source file, working folder, hints, etc.)
    /// @return vok on success, error code on failure
    verr Unpack(sInParams & params);

    // 1. Проверяем первые 6 байт файла (Header):
    // - 4 bytes "PSHK"
    // - mver == 0
    // - sver == 1
    // 2. Если совпадает то читаем полный header

    static const size_t err_base_VHPack81Restore = 5000;

    private:

        PushkFileHeaderR010 hdr;

        VHPack81Track arrTracks[16];

        KeysDB tblgkeys;

        /** @brief Точное число бит, потреблённых областью GKeys последнего `RecoverGlobalKeys()`. */
        uint32_t gkeysbits = 0;

        /**
         * @brief Позиция начала Huffman-потока в битах.
         * @details Текущая pack-сторона склеивает GKeys и Huffman как байтовые
         *          массивы, поэтому Huffman начинается с `RoundBytes(gkeysbits) * 8`,
         *          а не с `gkeysbits`.
         */
        uint32_t huffstartbits = 0;

        /**
         * @brief Reads and validates the PUSHK file header from an open file.
         *
         * @details Reads the on-disk PushkFileHeaderR010 from the beginning of the
         *          file and validates the magic signature ("PSHK"), the major
         *          version (mver == 0) and the minor version (sver == 1).
         *          On success the header is kept in the member hdr.
         *
         * @param file File opened in read mode; the header is read from offset 0.
         * @return vok on success, error code on validation/I/O failure.
         */
        verr LoadHeader(VHFile &file);

        verr verrmsgi(uint16_t err, const std::string & msg)
        {
            return verrmsg(err_base_VHPack81Restore + err, msg);
        }

        /**
         * @brief Returns a human-readable text name for a PUSHK v81 data type.
         *
         * @param dType Data type byte from the file header (DataArrType value).
         * @return Text name of the data type, "unknown" for out-of-range values.
         */
        std::string dataTypeAsText(uint8_t dType);

        // читает содержимое файла (без содержимого header) и возвращает в виде массива
        std::vector<uint8_t> ReadFileContent(uint32_t contentsize, VHFile & file);

        /** вычисляет файтическое CRC32 и сверяет значение с `hdrcrc` */
        verr CheckSourceFileCRC32(const std::vector<uint8_t> & arrcontent, uint32_t hdrcrc);

        /** @brief Reads the number of data blocks from the content prefix (first byte).
         *
         * @param arrcontent Content array read by ReadFileContent().
         * @return Number of data blocks, 0 when the content array is empty.
         */
        size_t ReadDataBlocksCount(const std::vector<uint8_t> & arrcontent);

        /** первый байт - число блоков,
         * далее следует массив uint16_t size[] с размерами блоков в байтах */
        std::vector<uint16_t> ReadDataBlockSizes(const std::vector<uint8_t> & arrcontent);

        /**
         * @brief Раскладывает блоки данных контейнера по трекам конвейера.
         *
         * @details Блоки данных контейнера хранятся в том же порядке, в котором
         *          pack-сторона сериализовала финальные треки
         *          (VHPack81Pipeline::GetPipelineSerializedBlocks()), поэтому
         *          блок с индексом i записывается в трек arrSerializedTracks[i].
         *          Ожидается layout контента:
         *          [1 байт: N][N × uint16_t LE: размеры блоков][данные блоков].
         *
         * @param dType Тип данных контейнера (DataArrType).
         * @param arrcontent Контент контейнера, прочитанный ReadFileContent().
         * @return vok при успехе; verrInvalidBlockSizes — префикс/размеры
         *         невалидны; verrInvalidDataType — для типа нет списка
         *         сериализуемых треков; verrSerializedTracksMismatch — число
         *         блоков не совпало с числом сериализуемых треков;
         *         verrInvalidTrackId — некорректный id трека в пресете.
         */
        verr ReadDataBlockAsTracks(uint8_t dType, const std::vector<uint8_t> & arrcontent);

        /**
         * @brief Восстанавливает таблицу глобальных ключей `tblgkeys` из битового префикса трека.
         *
         * @details
         * Формат области GKeys (MSB-first) записывает
         * `VHPck81OutBitStream::BitstreamWriteGlobalKeys()`:
         * 2 байта `count - 1`, затем для каждого ключа 2 бита типа и тело
         * ключа (single / mono / multi / upstairs). После разбора заполняются:
         * - `tblgkeys` — восстановленная база ключей;
         * - `gkeysbits` — точное число потреблённых бит;
         * - `huffstartbits` — байт-выровненный старт Huffman-потока.
         *
         * Читатель @p bs приходит уже настроенным на трек вызывающим кодом, чтобы
         * после разбора GKeys можно было выровнять позицию и продолжить чтение
         * Huffman-потока тем же объектом.
         *
         * @param bs Читатель, привязанный к содержимому трека (`Setup`).
         * @return vok при успехе; verrGKeysTruncated — пустой поток или ключ
         *         выходит за границы; verrGKeysEntry — недопустимый тип ключа.
         */
        verr RecoverGlobalKeys(VHPack81InBitStream &bs);

        /**
         * @brief Читает тело ключа типа single (1 байт).
         * @param bs Читатель битового потока, позиционированный на тело ключа.
         * @param key Приёмник ключа (обнулён вызывающим).
         * @return vok при успехе.
         */
        verr ReadKeySingle(VHPack81InBitStream & bs, sKey & key);

        /**
         * @brief Читает тело ключа типа mono (длина 6 бит + повторяемый байт).
         * @param bs Читатель битового потока, позиционированный на тело ключа.
         * @param key Приёмник ключа (обнулён вызывающим).
         * @return vok при успехе.
         */
        verr ReadKeyMono(VHPack81InBitStream & bs, sKey & key);

        /**
         * @brief Читает тело ключа типа multi (разрядность 3 бита, длина 6 бит, байты).
         * @param bs Читатель битового потока, позиционированный на тело ключа.
         * @param key Приёмник ключа (обнулён вызывающим).
         * @return vok при успехе.
         */
        verr ReadKeyMulti(VHPack81InBitStream & bs, sKey & key);

        /**
         * @brief Читает тело ключа типа upstairs (длина 6 бит, from, step).
         * @param bs Читатель битового потока, позиционированный на тело ключа.
         * @param key Приёмник ключа (обнулён вызывающим).
         * @return vok при успехе.
         */
        verr ReadKeyUpst(VHPack81InBitStream & bs, sKey & key);

        /**
         * @brief Коды узлов TCode (2-битный preorder-код внутреннего узла).
         * @note Значения совпадают с `Pack81Huff::enNodeType`.
         */
        enum enHuffmanNode
        {
            eHuffNodeF = 0,    ///< оба потомка — листья, вес 2
            eHuffNodeL = 1,    ///< внутренний только левый, вес 1
            eHuffNodeR = 2,    ///< внутренний только правый, вес 1
            eHuffNodeB = 3     ///< оба потомка внутренние, вес 0
        };

        /** @brief Предел числа листьев блока: `tcodeN - 1 < 0x80` → `#leaves <= 129`. */
        static constexpr uint16_t kHuffmanMaxLeaves = 129;

        /** @brief Дерево Huffman-блока, восстановленное из TCode. */
        struct sHuffmanTree
        {
            std::vector<uint16_t> left;    ///< Индексы левых потомков (у листьев не используется)
            std::vector<uint16_t> right;   ///< Индексы правых потомков (у листьев не используется)
            uint16_t leaves = 0;           ///< Число листьев (#leaves) — размер массива local idx
            uint16_t entries = 0;          ///< Число внутренних узлов (tcodeN)
            uint16_t leafnum = 0;          ///< Счётчик нумерации листьев при построении дерева
        };

        /**
         * @brief Восстанавливает трек `restored_track_id` из Huffman-потока трека `packed_track_id`.
         *
         * @details
         * Этап 5 распаковки: читает область GKeys из packed-трека, выравнивает
         * позицию до байта (`huffstartbits`) и декодирует все Huffman-блоки,
         * применяя к ним правило конца потока (остаток <= 7 бит — добивка).
         * Результат записывается в `arrTracks[restored_track_id]`.
         *
         * @param packed_track_id Трек с упакованным содержимым (выход `HuffPack*`).
         * @param restored_track_id Трек-приёмник восстановленных данных.
         * @param bsize Размер блока кодирования оператора (256/512/1024), 0 — без проверки.
         * @return vok при успехе; verrInvalidTrackId — id вне 0..15;
         *         verrGKeysTruncated/verrGKeysEntry — ошибки области GKeys;
         *         verrTcodeStream/verrLocalIdx/verrHuffStream — ошибки Huffman-потока.
         */
        verr UnpackHuffman(uint8_t packed_track_id, uint8_t restored_track_id, uint16_t bsize);

        /**
         * @brief Размер блока кодирования Huffman для оператора `HuffPack*`.
         * @param opid Идентификатор оператора конвейера.
         * @return 256/512/1024 для `HuffPack256/512/1024`, иначе 0.
         */
        static uint16_t HuffmanBlockSize(OperatorID opid);

        /**
         * @brief Декодирует все Huffman-блоки потока в `arrout`.
         *
         * @details Пока в потоке остаётся не менее 8 непрочитанных бит, читается
         * очередной блок (правило §7.4 формата). Остаток 0..7 бит считается
         * добивкой и не разбирается.
         *
         * @param bs Читатель, позиционированный на первый блок Huffman-потока.
         * @param arrout Приёмник восстановленных байтов (накапливается).
         * @param bsize Предел размера одного блока в байтах, 0 — без проверки.
         * @return vok при успехе; коды ошибок декодирования блока;
         *         verrHuffStream — пустой поток, переполнение или превышение `bsize`.
         */
        verr DecodeHuffmanBlocks(VHPack81InBitStream &bs, std::vector<uint8_t> &arrout, uint16_t bsize);

        /**
         * @brief Декодирует один Huffman-блок.
         *
         * @details Ветки формата: `A = 0` — один повтор ключа (счётчик не пишется);
         * `A = 1, B = 0` — один ключ и 8-битный счётчик повторов;
         * `A = 1, B = 1` — полное дерево (TCode + local idx + пути).
         *
         * @param bs Читатель, позиционированный на начало блока.
         * @param arrout Приёмник восстановленных байтов (накапливается).
         * @return vok при успехе; verrLocalIdx — индекс ключа вне tblgkeys;
         *         verrTcodeStream/verrHuffStream — ошибки потока.
         */
        verr DecodeHuffmanBlock(VHPack81InBitStream &bs, std::vector<uint8_t> &arrout);

        /**
         * @brief Декодирует ветку `A = 1, B = 1`: TCode → local idx → пути.
         *
         * @param bs Читатель, позиционированный на байт `tcodeN - 1`.
         * @param arrout Приёмник восстановленных байтов (накапливается).
         * @return vok при успехе; verrTcodeStream/verrLocalIdx/verrHuffStream.
         */
        verr DecodeHuffmanTreeBlock(VHPack81InBitStream &bs, std::vector<uint8_t> &arrout);

        /**
         * @brief Читает TCode блока: байт `tcodeN - 1` и `tcodeN` двухбитных узлов.
         *
         * @param bs Читатель, позиционированный на байт `tcodeN - 1`.
         * @param arrtcode Приёмник кодов узлов (при успехе ровно `entries` элементов).
         * @param entries Приёмник числа внутренних узлов (`tcodeN`).
         * @return vok при успехе; verrTcodeStream — длина вне потока или `>= 0x80`.
         */
        verr ReadTcode(VHPack81InBitStream &bs, std::vector<uint8_t> &arrtcode, uint16_t &entries);

        /**
         * @brief Строит дерево из TCode с нумерацией листьев, совпадающей с encoder.
         *
         * @details Проверяет инвариант полного бинарного дерева
         * `#leaves == tcodeN + 1` и предел `kHuffmanMaxLeaves`. Листья
         * нумеруются в порядке `Pack81Huff::autoenum()`: для `F` — левый, затем
         * правый; для `L` — сначала правый лист, затем левое поддерево;
         * для `R` — сначала левый лист; для `B` — левое поддерево, затем правое.
         * Номер листа равен индексу в массиве local idx.
         *
         * @param arrtcode Коды узлов, прочитанные `ReadTcode()`.
         * @param tree Приёмник дерева.
         * @return vok при успехе; verrTcodeStream — форма/инварианты нарушены.
         */
        verr BuildTreeFromTCode(const std::vector<uint8_t> &arrtcode, sHuffmanTree &tree);

        /**
         * @brief Рекурсивно разбирает один узел TCode в preorder.
         *
         * @param nodeid Индекс текущего (внутреннего) узла дерева.
         * @param tcidx Текущая позиция в `arrtcode` (сквозной счётчик обхода).
         * @param arrtcode Коды узлов блока.
         * @param tree Строящееся дерево.
         * @param nextfree Свободный индекс внутреннего узла для следующего потомка.
         * @return vok при успехе; verrTcodeStream — выход за границы/конец TCode.
         */
        verr BuildTreeNode(
            uint16_t nodeid,
            size_t &tcidx,
            const std::vector<uint8_t> &arrtcode,
            sHuffmanTree &tree,
            uint16_t &nextfree);

        /**
         * @brief Декодирует пути `repscnt` повторов по готовому дереву.
         *
         * @param bs Читатель, позиционированный на первый бит путей.
         * @param tree Дерево блока.
         * @param arrlocalidx Массив local idx (глобальные индексы `tblgkeys`) по листьям.
         * @param repscnt Число повторов в блоке.
         * @param arrout Приёмник восстановленных байтов (накапливается).
         * @return vok при успехе; verrLocalIdx/verrTcodeStream/verrHuffStream.
         */
        verr DecodeTreePaths(
            VHPack81InBitStream &bs,
            const sHuffmanTree &tree,
            const std::vector<uint8_t> &arrlocalidx,
            uint16_t repscnt,
            std::vector<uint8_t> &arrout);

        /**
         * @brief Дописывает в `arrout` байты ключа `tblgkeys[keyidx]` `repscnt` раз.
         *
         * @param keyidx Глобальный индекс ключа (из local idx).
         * @param repscnt Число повторов ключа.
         * @param arrout Приёмник восстановленных байтов (накапливается).
         * @return vok при успехе; verrLocalIdx — индекс вне `tblgkeys`.
         */
        verr AppendKey(uint8_t keyidx, uint16_t repscnt, std::vector<uint8_t> &arrout);

        /**
         * @brief Размер блока RDROP для оператора `CellsRDrop*`.
         * @param opid Идентификатор оператора конвейера.
         * @return 32/64/2048 для `CellsRDrop32/64/2048`, иначе 0.
         */
        static uint16_t RDropBlockSize(OperatorID opid);

        /**
         * @brief Обратный фильтр Cells/rdrop: сборка массива из split-данных и RDROP-таблицы.
         *
         * @details Вызывает VHExtTool3RDrop в режиме merge. Параметры блока должны
         *          совпадать с pack-вызовом (`VHPack81Operator::ApplyFilter_CellsRDrop`):
         *          `count = arrbin.size() / bsize`, смещение в merge только 0.
         *
         * @param arrbin Split-данные (трек dst1 оператора, распакованный Huffman-стадией).
         * @param arrtbl RDROP-таблица (трек dst2 оператора; `arrtbl[0]` — число слоёв ≤ 16).
         * @param arrdst Приёмник восстановленного массива.
         * @param offs Смещение в байтах; для merge допускается только 0.
         * @param count Число блоков (как на pack-стороне).
         * @param bsize Размер блока RDROP: 32/64/2048.
         * @param workingfolder Базовая папка стадии (файлы размещаются в подпапке rdrop).
         * @return vok при успехе; verrRDropStream — пустая папка/входы, неверные
         *         параметры блока, ошибка утилиты или пустой результат merge.
         */
        verr RDropMerge(
            const std::vector<uint8_t> &arrbin,
            const std::vector<uint8_t> &arrtbl,
            std::vector<uint8_t> &arrdst,
            size_t offs,
            size_t count,
            size_t bsize,
            const std::string &workingfolder);

        /**
         * @brief Обратный фильтр Move: восстановление массива из moved-трека.
         *
         * @details Зеркально `VHPack81Operator::ApplyFilter_VHCELLS256` /
         *          `ApplyFilter_ZxMove`: вызывает `VHExtTool1Move::CallMoveTool`
         *          с обратным пресетом (`*_br`), который получается swap-ом
         *          `src`/`dst` прямого пресета при том же `counter`. Смещение
         *          всегда 0 (как на pack-стороне).
         *
         * @param opid Идентификатор оператора конвейера (`CellsMove`, `ZxMove`).
         * @param arrmoved Moved-данные (трек dst1 оператора; на распаковке уже
         *        распакованный Huffman-стадией).
         * @param arrdst Приёмник восстановленного массива.
         * @param workingfolder Базовая папка стадии (файлы размещаются в подпапке move).
         * @return vok при успехе; verrMoveStream — пустая папка/вход, неподдержанный
         *         оператор, ошибка утилиты (код в тексте), пустой результат или
         *         несовпадение размера результата с входом.
         */
        verr MoveUnfilter(
            OperatorID opid,
            const std::vector<uint8_t> &arrmoved,
            std::vector<uint8_t> &arrdst,
            const std::string &workingfolder);

        /**
         * @brief Обратный фильтр `Bf16Split`: сборка BF16-массива из `e8` и `sm8`.
         *
         * @details Зеркально `VHPack81Operator::ApplyFilter_Bf16Split`, но без
         *          внешней утилиты: `pushk2pre4bf16` умеет только split, обратная
         *          сборка выполняется в проекте. На распаковке экспоненты лежат
         *          в треке dst1 оператора, `sm8` (знак + мантисса) — в треке dst2
         *          (сырой блок контейнера), собранный массив пишется в src-трек.
         *
         *          Раскладка BF16 (`uint16_t`, little-endian):
         *          `value = ((sm8 & 0x80) << 8) | (e8 << 7) | (sm8 & 0x7F)`.
         *
         * @param arre8 Экспоненты, 1 байт на значение (трек dst1).
         * @param arrsm8 Знак (бит 7) + мантисса (биты 6-0), 1 байт на значение (трек dst2).
         * @param arrdst Приёмник восстановленного массива (2 байта на значение).
         * @return vok при успехе; verrBf16Stream — пустой вход или размеры
         *         `e8`/`sm8` не совпадают.
         */
        verr Bf16Merge(
            const std::vector<uint8_t> &arre8,
            const std::vector<uint8_t> &arrsm8,
            std::vector<uint8_t> &arrdst);

        /**
         * @brief Записывает восстановленный массив в файл результатов `-dstfile`.
         *
         * @details Финальная стадия `Unpack()`: содержимое корневого трека пресета
         *          (src-трек первого оператора) — восстановленный исходный файл.
         *          Размер сверяется с `hdr.fsize`; каталоги пути назначения
         *          создаются автоматически (`VHFSYS::WriteVectorToFile`).
         *
         * @param dstfile Путь файла результатов (`params.getDstFile()`).
         * @param arrrestored Восстановленный массив (корневой трек пресета).
         * @param origsize Ожидаемый размер исходного файла из заголовка (`hdr.fsize`).
         * @return vok при успехе; verrRestoredFile — пустой путь/массив,
         *         несовпадение размера с `hdr.fsize` или ошибка записи файла.
         */
        verr SaveRestoredFile(
            const std::string &dstfile,
            const std::vector<uint8_t> &arrrestored,
            size_t origsize);
};
