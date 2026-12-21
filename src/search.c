int findByteSequence(unsigned char *buffer, int bufferLen, unsigned char *key, int keyLen) {
    for (int i = 0; i<bufferLen; ++i) {
        if (buffer[i] == key[0]) {
            for (int j = 1; j<keyLen; ++j) {
                if (buffer[i+j] != key[j]) {
                    break;
                }
                else if (j+1 == keyLen) {
                    return i;
                }
            }
        }
    }
    return -1;
}