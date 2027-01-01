# Levi Seed Cracker

* #### Minecraft bedrock 1.26.60 seed cracker. Windows levilamina client mod.

### Demo Video
[![Minecraft bedrock seed cracker 1.26.60 LeviLamina mod](https://img.youtube.com/vi/XUtaw0K7c20/maxresdefault.jpg)](https://www.youtube.com/watch?v=XUtaw0K7c20)


### Hardware requirement
* #### Need levilamina 26.60 and a gpu with opencl.

### World version
* #### Full seed search needs overworld chunks generated in bedrock 26.50 to 26.60.
* #### Biome search defaults to cubiomes MC_26_3, which matches those worlds.
* #### Trial chambers are required for the mid 16 search, and this placement matches bedrock 1.21.3 and later.
* #### Village, outpost, temple, witch hut, and buried treasure placement matches bedrock 1.18 and later, but that alone is not enough for a full search.
* #### Old chunks keep the generation of the version they were made in. Mixing old and new chunks in one search will fail.

### How to use the mod
* #### Insert opens the menu. walk around so it finds structures and biomes, then start seed search.

### build

```
xmake f -y -p windows -a x64 -m release
xmake
```

### Mod install
* #### Add [Levi-Seed-Cracker](bin/Levi-Seed-Cracker) to your Levi Mod folder.

### Contribution
* #### Issues and prs are welcome.

### License
* #### CC0. 
* #### Third party notices in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)
