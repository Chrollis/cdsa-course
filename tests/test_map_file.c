#include "map_file.h"
#include <stdio.h>
#include <string.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

static int check_error(const char* text, MapFileStatus expected_status, int expected_line) {
    Map map = {0};
    MapFileError error = {0};
    const MapFileStatus status = map_parse_text(
        text, (int)strlen(text), &map, &error);

    CHECK(status == expected_status);
    CHECK(error.status == expected_status);
    CHECK(error.line == expected_line);
    CHECK(map.cities.data == NULL && map.places.data == NULL);
    return 0;
}

int main(void) {
    {
        const char* text =
            "CDSA-MAP 1\r\n"
            "# a comment\r\n"
            "CITY 1 \"Shanghai\"\r\n"
            "PLACE 4294967297 31.2304 121.4737 \"People Square\"\r\n"
            "PLACE 4294967298 31.2400 121.4900 \"Bund\"\r\n"
            "ROAD 4294967297 4294967298\r\n"
            "CITY 2 \"Suzhou\"\r\n"
            "PLACE 8589934593 31.2990 120.5853 \"Guanqian Street\"\r\n"
            "ROAD 8589934593 4294967297\r\n"
            "ROAD 4294967297 8589934593\r\n";

        Map map = {0};
        MapFileError error = {0};
        CHECK(map_parse_text(text, (int)strlen(text), &map, &error) == MAP_FILE_OK);
        CHECK(vector_size(&map.cities) == 2);
        CHECK(vector_size(&map.places) == 3);

        const int p0 = map_find_place_index(&map, 4294967297ULL);
        const int p1 = map_find_place_index(&map, 4294967298ULL);
        const int p2 = map_find_place_index(&map, 8589934593ULL);
        CHECK(p0 == 0 && p1 == 1 && p2 == 2);

        const Place* people = (const Place*)vector_get_const(&map.places, p0);
        const Place* bund = (const Place*)vector_get_const(&map.places, p1);
        const Place* guanqian = (const Place*)vector_get_const(&map.places, p2);
        CHECK(strcmp(people->name, "People Square") == 0);
        CHECK(strcmp(bund->name, "Bund") == 0);
        CHECK(strcmp(guanqian->name, "Guanqian Street") == 0);
        CHECK(vector_size(&people->roads) == 2);
        CHECK(vector_size(&bund->roads) == 0);
        CHECK(vector_size(&guanqian->roads) == 1);

        const Road* road = (const Road*)vector_get_const(&people->roads, 0);
        CHECK(road->to_index == p1);
        CHECK(road->distance > 0.0);

        map_destroy(&map);
    }

    {
        const char* text = "CDSA-MAP 1\nCITY 1 \"A \\\"quoted\\\" city\"\n";
        Map map = {0};
        MapFileError error = {0};
        CHECK(map_parse_text(text, (int)strlen(text), &map, &error) == MAP_FILE_OK);
        const City* city = (const City*)vector_get_const(&map.cities, 0);
        CHECK(strcmp(city->name, "A \"quoted\" city") == 0);
        map_destroy(&map);
    }

    {
        CHECK(check_error("WRONG 1\n", MAP_FILE_ERR_HEADER, 1) == 0);
        CHECK(check_error("CDSA-MAP 2\n", MAP_FILE_ERR_HEADER, 1) == 0);
        CHECK(check_error("CDSA-MAP 1 extra\n", MAP_FILE_ERR_SYNTAX, 1) == 0);
        CHECK(check_error("CDSA-MAP 1\nCITY x \"A\"\n", MAP_FILE_ERR_BAD_NUMBER, 2) == 0);
        CHECK(check_error("CDSA-MAP 1\nCITY 1 \"A\"\nCITY 1 \"B\"\n",
                          MAP_FILE_ERR_DUPLICATE_ID, 3) == 0);
        CHECK(check_error("CDSA-MAP 1\nPLACE 1 0 0 \"P\"\n", MAP_FILE_ERR_SYNTAX, 2) == 0);
        CHECK(check_error("CDSA-MAP 1\nCITY 1 \"unterminated\n", MAP_FILE_ERR_BAD_STRING, 2) == 0);
        CHECK(check_error("CDSA-MAP 1\nCITY 1 \"0123456789012345678901234567890123456789012345678901234567890123\"\n",
                          MAP_FILE_ERR_NAME_TOO_LONG, 2) == 0);
        CHECK(check_error("CDSA-MAP 1\nCITY 1 \"A\"\nPLACE 1 0 0 \"P\"\nROAD 1 2\n",
                          MAP_FILE_ERR_UNKNOWN_PLACE, 4) == 0);
    }

    {
        const char* text =
            "CDSA-MAP 1\n"
            "CITY 1 \"Shanghai\"\n"
            "PLACE 1 31.23 121.47 \"P\"\n"
            "ROAD 1 1\n";
        const char* path = "test_map_file_tmp.txt";
        FILE* file = fopen(path, "wb");
        CHECK(file != NULL);
        CHECK(fwrite(text, 1, strlen(text), file) == strlen(text));
        CHECK(fclose(file) == 0);

        Map map = {0};
        MapFileError error = {0};
        CHECK(map_read_from_file(path, &map, &error) == MAP_FILE_OK);
        CHECK(vector_size(&map.cities) == 1);
        CHECK(vector_size(&map.places) == 1);
        map_destroy(&map);
        remove(path);
    }

    {
        Map map = {0};
        MapFileError error = {0};
        CHECK(map_read_from_file("this_file_does_not_exist.txt", &map, &error)
            == MAP_FILE_ERR_OPEN);
        CHECK(error.status == MAP_FILE_ERR_OPEN);
    }

    {
        Map map = {0};
        MapFileError error = {0};
        CHECK(map_read_from_file(TEST_DATA_DIR "/sample.map", &map, &error) == MAP_FILE_OK);
        CHECK(vector_size(&map.cities) == 2);
        CHECK(vector_size(&map.places) == 3);
        map_destroy(&map);
    }

    return 0;
}
