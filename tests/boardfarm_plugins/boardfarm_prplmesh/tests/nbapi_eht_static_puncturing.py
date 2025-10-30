# SPDX-License-Identifier: BSD-2-Clause-Patent
# SPDX-FileCopyrightText: 2025 the prplMesh contributors (see AUTHORS.md)
# This code is subject to the terms of the BSD+Patent license.
# See LICENSE file for more details.

from .prplmesh_base_test import PrplMeshBaseTest
from boardfarm.exceptions import SkipTest
from opts import debug

from time import sleep
import environment as env


class NbapiStaticPuncturing(PrplMeshBaseTest):
    '''
    Testing Handling of Static Puncturing in Agent
    '''

    @env.process_faults_check
    def runTest(self):
        try:
            agent = self.dev.DUT.agent_entity
            controller = self.dev.lan.controller_entity
        except AttributeError as ae:
            raise SkipTest(ae)

        self.dev.DUT.wired_sniffer.start(self.__class__.__name__ + "-" + self.dev.DUT.name)

        # Add Access Point object and set up parameters for it
        self.configure_ssids_clear()

        ssid_val = "ehtSSID"
        de_network = "Device.WiFi.DataElements.Network"
        ssid_nbapi_input = self.configure_ssid(ssid_val, "Fronthaul",
                                               {"Band5GL": True, "Band5GH": True})
        ssid_nbapi_sec_path = ssid_nbapi_input + ".Security"
        controller.nbapi_set_parameters(ssid_nbapi_sec_path, {"ModeEnabled": "WPA2-Personal"})
        controller.nbapi_set_parameters(ssid_nbapi_sec_path, {"KeyPassphrase": "password"})
        controller.nbapi_command(de_network, "AccessPointCommit")

        sleep(5)

        # we expect to have one BSS on the 5GHz Radio; only one
        function_prefix = de_network + ".Device.*.Radio.*.BSS.[SSID==\"" + ssid_val + "\"]."
        function_name = "SetEHTOperations"
        full_exec_path = function_prefix + function_name
        debug(f"search path for SetEHTOperations {full_exec_path}")
        # bwl::dummy has a hardcoded list of possible channels
        # "36,40,44,48,52,56,60,64"
        expected_results = {
            "000000": "",
            "000001": "36",
            "000010": "40",
            "000011": "36,40",
            "000100": "44",
            "001000": "48",
            "001111": "36,40,44,48",
            "110000": "52,56",
        }
        # executing after NbapiAccessPoint; NbapiAccessPoint will have performed a log roll
        for input, result in expected_results.items():
            '''
            function_args = {"parameters":
                             {"DisabledSubchannelBitmap": int(input, 2)}
                             }
            '''
            function_args = "(DisabledSubchannelBitmap={})".format(int(input, 2))
            #controller.nbapi_command(function_prefix, function_name, function_args)
            bacli_command = full_exec_path + function_args
            controller.ba_cli_command(bacli_command)
            sleep(2)
            self.check_log(agent.radios[1], "disabled sub channels are {} exactly".
                           format(result))
