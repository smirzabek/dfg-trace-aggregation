# Input logs and integrity checks

The keys in the table match [the input catalog](../v13/catalog.json). It stores the exact download locations and SHA-256 checksums. The [ordered-table checksums](../v13/datasets.csv) cover the CASE and TIME event sequences. The 16 main logs contain 63,788 traces and 1,035,088 events. Each log contributes four settings. The three larger reference logs are analysed separately.

Use the catalog key followed by .xes even when the source stream is gzip-compressed. Do not recompress the original bytes. Read the terms on each dataset record before reuse.

| File | Group | Traces | Events | Source |
| --- | --- | ---: | ---: | --- |
| c13.xes | Main | 1,487 | 6,660 | [4TU record](https://doi.org/10.4121/uuid:c2c3b154-ab26-4b31-a0e8-8f2350ddac11) |
| dd20.xes | Main | 10,500 | 56,437 | [4TU record](https://doi.org/10.4121/uuid:3f422315-ed9d-4882-891f-e180b5b4feb5) |
| h11.xes | Main | 1,143 | 150,291 | [4TU record](https://doi.org/10.4121/uuid:d9769f3d-0ab0-4fb8-803b-0d1120ffcf54) |
| i13.xes | Main | 7,554 | 65,533 | [4TU record](https://doi.org/10.4121/uuid:500573e6-accc-4b0c-9576-aa5468b10cee) |
| id20.xes | Main | 6,449 | 72,151 | [4TU record](https://doi.org/10.4121/uuid:2bbf8f6a-fc50-48eb-aa9e-c4ea5ef7e8c5) |
| l12.xes | Main | 13,087 | 262,200 | [4TU record](https://doi.org/10.4121/uuid:3926db30-f712-4394-aebc-75976070e91f) |
| m1.xes | Main | 1,199 | 52,217 | [4TU record](https://doi.org/10.4121/uuid:31a308ef-c844-48da-948c-305d167a0ec1) |
| m2.xes | Main | 832 | 44,354 | [4TU record](https://doi.org/10.4121/uuid:31a308ef-c844-48da-948c-305d167a0ec1) |
| m3.xes | Main | 1,409 | 59,681 | [4TU record](https://doi.org/10.4121/uuid:31a308ef-c844-48da-948c-305d167a0ec1) |
| m4.xes | Main | 1,053 | 47,293 | [4TU record](https://doi.org/10.4121/uuid:31a308ef-c844-48da-948c-305d167a0ec1) |
| m5.xes | Main | 1,156 | 59,083 | [4TU record](https://doi.org/10.4121/uuid:31a308ef-c844-48da-948c-305d167a0ec1) |
| o13.xes | Main | 819 | 2,351 | [4TU record](https://doi.org/10.4121/uuid:3537c19d-6c64-4b1d-815d-915ab0e479da) |
| pt20.xes | Main | 2,099 | 18,246 | [4TU record](https://doi.org/10.4121/uuid:5d2fe5e1-f91f-4a3b-ad9b-9e4126870165) |
| rp20.xes | Main | 6,886 | 36,796 | [4TU record](https://doi.org/10.4121/uuid:895b26fb-6f25-46eb-9e48-0dca26fcd030) |
| sep.xes | Main | 1,050 | 15,214 | [4TU record](https://doi.org/10.4121/uuid:915d2bfb-7e84-49ad-a286-dc35f063a460) |
| tp20.xes | Main | 7,065 | 86,581 | [4TU record](https://doi.org/10.4121/uuid:ea03d361-a7cd-4f5e-83d8-5fbdf0362550) |
| b17.xes | Reference | 31,509 | 1,202,267 | [4TU record](https://doi.org/10.4121/uuid:5f3067df-f10b-45da-b98b-86ae4c7a310b) |
| b19.xes | Reference | 251,734 | 1,595,923 | [4TU record](https://doi.org/10.4121/uuid:d06aff4b-79f0-45e6-8ec8-e19730c248f1) |
| rtf.xes | Reference | 150,370 | 561,470 | [4TU record](https://doi.org/10.4121/uuid:270fd440-1057-4fb9-89a9-b699b47990f5) |

## Replay with the original sources

Use an external directory to keep the source logs separate from the repository. The fetch step checks each source hash and refuses to replace an existing file with unexpected contents.

    python3 fetch.py ../xes
    python3 verify.py --input ../xes

The full replay regenerates deterministic outputs. To collect new timings use the [measurement instructions](../REPRODUCIBILITY.md). Changes in hardware, file caching and scheduling affect the measurements.
