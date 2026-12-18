"""Tests of gen_db_stations.py (python -m unittest discover -s tools)."""

import io
import os
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_db_stations  # noqa: E402

# Shaped like OpenStation; stations and numbers are invented.
NETEX = """<?xml version="1.0" encoding="UTF-8"?>
<PublicationDelivery xmlns="http://www.netex.org.uk/netex" version="1">
  <dataObjects><SiteFrame id="f"><stopPlaces>
    <StopPlace id="dhid:de:1:8000002" version="1">
      <keyList>
        <KeyValue><Key>EVA</Key><Value>8000002</Value></KeyValue>
        <KeyValue><Key>EVA</Key><Value>8090002</Value></KeyValue>
        <KeyValue><Key>DBINFRAGO_STATION_CATEGORY</Key><Value>2</Value></KeyValue>
      </keyList>
      <Name lang="de">Talheim  Hbf<Text lang="de">Talheim Hbf</Text></Name>
      <quays><Quay id="q"><keyList><KeyValue><Key>EVA</Key><Value>8099999</Value></KeyValue></keyList>
        <Name lang="de">Gleis 1 &amp; 2</Name></Quay></quays>
    </StopPlace>
    <StopPlace id="dhid:de:1:8000001" version="1">
      <keyList><KeyValue><Key>EVA</Key><Value>8000001</Value></KeyValue></keyList>
      <Name lang="de">Neu-Talheim "Ost"</Name>
    </StopPlace>
    <StopPlace id="dhid:de:1:x" version="1">
      <keyList><KeyValue><Key>RIL</Key><Value>XX</Value></KeyValue></keyList>
      <Name lang="de">Ohne Nummer</Name>
    </StopPlace>
  </stopPlaces></SiteFrame></dataObjects>
</PublicationDelivery>
"""


class GenDbStationsTest(unittest.TestCase):
    def test_stations(self):
        stations = gen_db_stations.read_stations(io.BytesIO(NETEX.encode("utf-8")))
        # Sorted by EVA; the first EVA of a station, never one of its parts;
        # no category is "-"; stations without EVA are left out.
        self.assertEqual([("8000001", "-", 'Neu-Talheim "Ost"'), ("8000002", "2", "Talheim Hbf")], stations)

    def test_cpp_file(self):
        text = gen_db_stations.cpp_file([("8000001", "-", 'A "B" ??'), ("8000002", "2", "Mühl\\bach")], "2026-12-18")
        self.assertIn('const char kStationListDate[] = "2026-12-18";', text)
        self.assertIn('    "8000001;-;A \\"B\\" \\?\\?\\n"\n', text)
        self.assertIn('    "8000002;2;Mühl\\\\bach\\n";\n', text)

    def test_main_date_and_size(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = os.path.join(tmp, "openstation-2026-12-18.xml")
            with open(path, "w", encoding="utf-8") as f:
                f.write(NETEX)
            with self.assertRaises(SystemExit) as e:  # far too few stations for the real file
                gen_db_stations.main([path])
            self.assertIn("only 2 stations", str(e.exception))
            undated = os.path.join(tmp, "openstation.xml")
            os.rename(path, undated)
            with self.assertRaises(SystemExit) as e:
                gen_db_stations.main([undated])
            self.assertIn("--date", str(e.exception))
            with mock.patch.object(gen_db_stations, "read_stations", return_value=[("8000001", "1", "X")] * 1000), \
                    mock.patch.object(gen_db_stations, "OUT_FILE", os.path.join(tmp, "out.cpp")), \
                    mock.patch("sys.stdout", io.StringIO()):
                gen_db_stations.main([undated, "--date", "2027-06-01"])
            with open(os.path.join(tmp, "out.cpp"), encoding="utf-8") as f:
                self.assertIn('"2027-06-01"', f.read())


if __name__ == "__main__":
    unittest.main()
