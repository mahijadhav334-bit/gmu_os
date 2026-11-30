#include <gmu/fs.h>

static gmu_fs_node_t nodes[GMU_FS_MAX_NODES];

static bool valid_name(const char *name) {
    if (!name || !name[0])
        return false;

    if (name[0] == '.' &&
        (name[1] == '\0' ||
         (name[1] == '.' && name[2] == '\0')))
        return false;

    for (uint32_t i = 0; i < GMU_FS_NAME_MAX; i++) {
        if (name[i] == '\0')
            return true;

        if (name[i] == '/' || name[i] == '\\')
            return false;
    }

    return false;
}

static bool valid_parent(uint16_t parent) {
    return parent < GMU_FS_MAX_NODES &&
           nodes[parent].used &&
           nodes[parent].type == GMU_FS_DIRECTORY;
}

static bool name_exists(uint16_t parent,
                        const char *name,
                        uint16_t ignore_id) {
    for (uint16_t i = 1; i < GMU_FS_MAX_NODES; i++) {
        if (i == ignore_id)
            continue;

        if (nodes[i].used &&
            nodes[i].parent == parent) {
            uint32_t j = 0;

            while (j < GMU_FS_NAME_MAX &&
                   nodes[i].name[j] == name[j] &&
                   name[j] != '\0')
                j++;

            if (nodes[i].name[j] == '\0' &&
                name[j] == '\0')
                return true;
        }
    }

    return false;
}

bool gmu_fs_init(void) {
    for (uint32_t i = 0; i < GMU_FS_MAX_NODES; i++) {
        nodes[i].used = false;
        nodes[i].size = 0;
        nodes[i].parent = 0;
        nodes[i].type = GMU_FS_FILE;

        for (uint32_t j = 0; j < GMU_FS_NAME_MAX; j++)
            nodes[i].name[j] = '\0';
    }

    nodes[GMU_FS_ROOT_ID].used = true;
    nodes[GMU_FS_ROOT_ID].type = GMU_FS_DIRECTORY;
    nodes[GMU_FS_ROOT_ID].parent = GMU_FS_ROOT_ID;
    nodes[GMU_FS_ROOT_ID].name[0] = '/';

    return true;
}

int32_t gmu_fs_create(uint16_t parent,
                      const char *name,
                      gmu_fs_type_t type) {
    if (!valid_parent(parent) || !valid_name(name))
        return -1;

    if (type != GMU_FS_FILE &&
        type != GMU_FS_DIRECTORY)
        return -1;

    if (name_exists(parent, name, GMU_FS_MAX_NODES))
        return -1;

    for (uint16_t i = 1; i < GMU_FS_MAX_NODES; i++) {
        if (!nodes[i].used) {
            nodes[i].used = true;
            nodes[i].type = type;
            nodes[i].parent = parent;
            nodes[i].size = 0;

            uint32_t j = 0;

            while (j < GMU_FS_NAME_MAX - 1 && name[j]) {
                nodes[i].name[j] = name[j];
                j++;
            }

            nodes[i].name[j] = '\0';

            return (int32_t)i;
        }
    }

    return -1;
}

bool gmu_fs_write(uint16_t id,
                  const void *data,
                  uint32_t size) {
    if (id >= GMU_FS_MAX_NODES ||
        !nodes[id].used ||
        nodes[id].type != GMU_FS_FILE ||
        size > GMU_FS_FILE_MAX_SIZE ||
        (size > 0 && !data))
        return false;

    const uint8_t *src = (const uint8_t *)data;

    for (uint32_t i = 0; i < size; i++)
        nodes[id].data[i] = src[i];

    nodes[id].size = size;
    return true;
}

uint32_t gmu_fs_read(uint16_t id,
                     void *buffer,
                     uint32_t offset,
                     uint32_t size) {
    if (id >= GMU_FS_MAX_NODES ||
        !nodes[id].used ||
        nodes[id].type != GMU_FS_FILE ||
        !buffer ||
        offset >= nodes[id].size)
        return 0;

    if (size > nodes[id].size - offset)
        size = nodes[id].size - offset;

    uint8_t *dst = (uint8_t *)buffer;

    for (uint32_t i = 0; i < size; i++)
        dst[i] = nodes[id].data[offset + i];

    return size;
}

bool gmu_fs_delete(uint16_t id) {
    if (id == GMU_FS_ROOT_ID ||
        id >= GMU_FS_MAX_NODES ||
        !nodes[id].used)
        return false;

    if (nodes[id].type == GMU_FS_DIRECTORY) {
        for (uint16_t i = 1; i < GMU_FS_MAX_NODES; i++) {
            if (nodes[i].used && nodes[i].parent == id)
                return false;
        }
    }

    nodes[id].used = false;
    nodes[id].size = 0;
    nodes[id].name[0] = '\0';

    return true;
}

bool gmu_fs_rename(uint16_t id, const char *new_name) {
    if (id == GMU_FS_ROOT_ID ||
        id >= GMU_FS_MAX_NODES ||
        !nodes[id].used ||
        !valid_name(new_name))
        return false;

    if (name_exists(nodes[id].parent, new_name, id))
        return false;

    uint32_t i = 0;

    while (i < GMU_FS_NAME_MAX - 1 && new_name[i]) {
        nodes[id].name[i] = new_name[i];
        i++;
    }

    nodes[id].name[i] = '\0';
    return true;
}

const gmu_fs_node_t *gmu_fs_get(uint16_t id) {
    if (id >= GMU_FS_MAX_NODES || !nodes[id].used)
        return 0;

    return &nodes[id];
}

uint16_t gmu_fs_count(uint16_t parent) {
    if (!valid_parent(parent))
        return 0;

    uint16_t count = 0;

    for (uint16_t i = 1; i < GMU_FS_MAX_NODES; i++) {
        if (nodes[i].used && nodes[i].parent == parent)
            count++;
    }

    return count;
}
