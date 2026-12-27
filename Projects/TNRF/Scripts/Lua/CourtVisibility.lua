-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/CourtVisibility.lua
--  Description: Static section visibility for the fixed John Gregory Court camera rail.
-- =====================================================================================================================

-- Each column corresponds to one stretch of the shot, starting at the local times below.
-- 1 keeps the section, 0 hides it. An unlisted object stays under normal camera culling.
-- These GUIDs belong only to the exterior sequence. Recheck the sight lines after moving
-- the camera or building. The playable flat uses its own scene and unrestricted camera.
local times={0,5.2,6.95,10.55,14.8,17.1}
local sections={
    ["001111"]={
        "2adc3ab878f9515d98a2dba40f0ff981", -- Marcel
        "a237dbe9e6b05013a4d2df89a915cdb1", -- Envelope
        "ba4dc7593c9252179ce1edc888fe9dc7", -- Bedroom door
        "52d52368765f597cbdcc169a5b9e4596", -- Desk
        "8e4427f590b95ed5b614401d0b0b230c", -- Display
        "b3e8ff811d825c95bdb349ad7bd86108", -- Desk gear
        "0588f04e22095b4ebca41928167d6d59", -- Coffee
        "cbaec57d9d82520e964b555dfc017bd5", -- Bed
        "9e203af331b15e898e9c8e28371333af", -- Bedside
        "b2db66b5d1095416abb41234c09c308c", -- Chest
        "0bbf7fdfc9eb5bce8114addbb7a715ec", -- Open drawer
        "d678777848335527816dd673df7db0f0", -- Printer
        "15aa864d45e35d3d8a6a2ff90febde39", -- Seat
        "912da93072d950208496d665116c5c7a", -- Phone
        "b9ece66fcee15ab4a1244b7d4ba434b6", -- Details
        "9570ea2256fe5635897e130b0aca860c", -- Side chair
        "3aaa28647a385327beb33ef9f4e7ef3b", -- Plaster
        "d615544515e452228d35400c3ccc4ca7", -- Preview
        "d5c1e2c4c5da5b058673af2b0d42dec3", -- Atelier bedroom Foregate Iron High fittings
        "4aca4fc6c64252d4b709008c9f117bc4", -- Atelier bedroom Foregate Iron Lighting
        "5707b562b45458d186abd76fd8b79729", -- Atelier bedroom Foregate Iron Plan
        "2a425615e0e4592684b3f650b462d3ad", -- Atelier bedroom Foregate Lead Plan
        "6f4d48e2d36e5e94b8d833d818aa930d", -- Atelier bedroom Foregate Linen High fittings
        "2e70fadfd767505ebb4522c40cb70737", -- Atelier bedroom Foregate Linen Plan
        "b50983db1da95008b4ad73c42c8d30ce", -- Atelier bedroom Foregate Paint High fittings
        "667938724a5d5d0183e2c1432d09aff2", -- Atelier bedroom Foregate Paint Plan
        "83a7401dbb225d4ab4b2c4332cb64ecb", -- Atelier bedroom Foregate Paving Plan
        "6091bedb238553e794c3d9a5b071ddae", -- Atelier bedroom Foregate Timber High fittings
        "93d22c1ca6695a4aa5b9e3b23c702cbb", -- Atelier bedroom Foregate Timber Plan
        "5ad15a53d0cb52a6bdd125d11859012b", -- Foregate Lead Study windows
        "102a0bd34397598cae155f7dc1ae0235", -- Foregate Linen Study windows
        "e6989a728c7b588cb6dec9ab6c4db4cb", -- Station Brick Study windows
    },
    ["100000"]={
        "755d890098b0573cb0b4a58e140d5bf1", -- Court elevation [-51.886, 9.777]
        "f59117ae429356099ad0965f8cceac0d", -- Court elevation [-51.886, 9.777]
        "b74eeec2717e55129b34c232d2d1db6f", -- Court elevation [-51.886, 9.777]
        "4b7b64904ac854dbb58113d80854ae22", -- Court elevation [-51.886, 9.777]
        "35b1ab51a0c055e29b039bb29e8e0571", -- Court elevation [-60.349, 41.347]
        "fcf1cc84ce3954d09f00ad29b730cff4", -- Court elevation [-60.349, 41.347]
        "4abe455d4043521882ff7c7a027ec48d", -- Wilson Roberts Court roofs
        "af29fbc16ead5828946f18bfae4938ad", -- Wilson Roberts Court roofs
        "da571e15271659e3859fb0f0e3e7a639", -- Foregate Iron L7
        "c29c23dcd82956e0a0e3824d34cdae59", -- Foregate Paving L4
        "3a1f4f7077865f478e285e6cbc2b8ccb", -- Foregate Paving L5
        "3c4757f2c00e53f8b12c7c80b7ed32a0", -- Foregate Paving L6
        "756af55d43d25ffeb0b1e5cb61b326eb", -- Foregate Paving L7
        "b5314bda1026552286795a5493843541", -- Foregate Iron / Section 6
        "e688bb8b5e21544d9fe3963ecc3eb795", -- Foregate Lead / Section 4
        "e386793052955a359a2a2dbca3078784", -- Foregate Lead L0 / Section 6
        "7101761444cc553b997e216edd9e4889", -- Foregate Lead L7 / Section 2
        "fd131ba35401537687ff9bda748b2d3a", -- Foregate Timber L4 / Section 2
    },
    ["000000"]={
        "62d2807cd426599aa4ce0a5fbb89a920", -- Court elevation [-51.886, 9.777]
        "6538a69cc85e50f79dcc160ee48d4ebc", -- Court elevation [-21.693, 36.676]
        "258fbfbfa174519daac33cdee1695004", -- Court elevation [-10.938, 21.363]
        "25ae2c1de9565e839aa0700f74581f6f", -- Court elevation [-10.183, 49.737]
        "f7468a39a6b65ed683cef8d3d184af02", -- Court elevation [-10.183, 49.737]
        "6ac6bac484555302921e11f7f465db80", -- Court elevation [-10.183, 49.737]
        "726a9977958f5ffdb4852f8c24760eaf", -- Court elevation [-10.183, 49.737]
        "217b67fd4f485ebc9fbfb1d760578712", -- Court elevation [-10.183, 49.737]
        "535df4f411b354bc9da152d1201f54d2", -- Court elevation [-32.96, 61.793]
        "1703760e17d653db953bfcc4c5873347", -- Court elevation [-32.96, 61.793]
        "d644436a590d5f02a3fafada5b7dcd95", -- Court elevation [-32.96, 61.793]
        "6360839b965b5d81a59a32952ad4dfbc", -- Court elevation [-32.96, 61.793]
        "69970c470c1f587197031f886d85dead", -- Court elevation [-32.96, 61.793]
        "fee7146555a0571495da0b73b423ba91", -- Court elevation [-65.012, 57.82]
        "b417fd9baf725c9aa2809e5b54c6e3d4", -- Court elevation [-65.012, 57.82]
        "88454aef3f8155a997af2ee249b6c664", -- Court elevation [-65.012, 57.82]
        "07ff67cd63e95dadad679bf82ada01aa", -- Court elevation [-65.012, 57.82]
        "ab8ad266e388548fadc6bca630706f91", -- Court elevation [-65.012, 57.82]
        "4530de2281375a0d8e3e53b28c6f7a15", -- Court elevation [-81.42, 53.427]
        "ef4028898be150789704658b43d41fdb", -- Court elevation [-81.42, 53.427]
        "11bac4f942e55f56bbce9059d0eda264", -- Court elevation [-81.42, 53.427]
        "a1a45517a3aa52de8de395a1fabbcb6a", -- Court elevation [-81.42, 53.427]
        "583808f5510559fb9e847ecaec1b9cd8", -- Court elevation [-81.42, 53.427]
        "dc56f889a4aa5b59b2edd75ed4b6e07d", -- Court elevation [-68.526, 5.314]
        "b6c5b4f1262c5f8fb5d50613a118dcd9", -- Court elevation [-68.526, 5.314]
        "44aefdd766c550c5a34e5ec947b669a5", -- Court elevation [-68.526, 5.314]
        "bb1b0ce96d0851afb21ff7b7a27cdfd7", -- Court elevation [-68.526, 5.314]
        "ebcbfdbef6785f429b2cdb4c1bae559a", -- Wilson Roberts Court roofs
        "1f6d5668fe0059feb2332e30695d5f3f", -- Wilson Roberts Court roofs
        "b54867118ee8562d9b6a68d383f23a61", -- Foregate Brick
        "be953b58a80155b6bf62d7db95ec41d9", -- Foregate Iron L8
        "ca0f44c356e0588ebd7e4497a35656ce", -- Foregate Timber L7
        "15bf121aa4835be8933d5069fdd9371f", -- Foregate Timber L3 / Section 2
        "49a5c352fdb359aa8be290b15d64b0b3", -- Foregate Timber L5 / Section 2
        "22da51005feb5dadbb248044853b9416", -- Foregate Timber L6 / Section 2
        "2b3ea514d82056228061d5ea1dfda296", -- Severn Ashlar / Section 23
        "2ada3c4f27dd56bf93cd6723ae59ce33", -- Severn Ashlar / Section 24
    },
    ["101000"]={
        "e240088837cb5ff89477fec3179432a0", -- Court elevation [-60.349, 41.347]
        "f376ba6c69c55ae4b75e82a0fe0afc52", -- Court elevation [-60.349, 41.347]
        "90482ecaa39054e0a6f1323d8130983f", -- Court elevation [-10.938, 21.363]
        "76ed9218a85e51c7af81053d6cbd3b08", -- Court elevation [-10.938, 21.363]
        "08dd0d3844b15b31ba7b6b12cdc7bcf8", -- Court elevation [2.917, 31.089]
        "96d5cff4679d5fb38144dcf119bbecc9", -- Court elevation [2.917, 31.089]
        "c7c32cf1bb4d548ebb6e793cdfeb5945", -- Court elevation [2.917, 31.089]
        "09dc6fa02b0956ae96de6e64fe9b2b9e", -- Court elevation [2.917, 31.089]
        "70b28109d11352dd9de2bb8595adb3f5", -- Foregate Paint
        "ecaf161489735abc987b41e70789b633", -- Foregate Iron / Section 3
        "d6d97c243ec851aea1411a7c6bfcd131", -- Foregate Iron / Section 4
        "6c52343bd86a5ee0b383609e94153513", -- Foregate Lead / Section 3
        "a3142646f0c855dbae0b2eb64534fc65", -- Foregate Lead L0 / Section 4
        "bac80428385254f6a578ccd06a3aeb30", -- Foregate Lead L0 / Section 8
    },
    ["001000"]={
        "7bbeeaf795bd5f16ba17ab2e351c962a", -- Court elevation [-36.163, 44.334]
        "e76ec96d1b60549397e779d96005fdd1", -- Court elevation [-36.163, 44.334]
        "fa1031a36262562f8e90c9e1bf1e0f9c", -- Court elevation [-36.163, 44.334]
        "f09a61b139bd52a79f6c727d322e196a", -- Court elevation [-36.163, 44.334]
        "5cc63c73c793533a939848488964d176", -- Court elevation [-21.693, 36.676]
        "b2255e6e910852f5a70a26f0545e3d60", -- Court elevation [-21.693, 36.676]
        "2d34a5ab711352979603b7eabd8a46ec", -- Court elevation [-21.693, 36.676]
        "62e52842b4815362bdf83d1b980686ca", -- Court elevation [-21.693, 36.676]
        "db5dbd98f68150faaaad71dd85cc8c76", -- Court elevation [-10.938, 21.363]
        "2c0521b49aa2512f8c252e2f7e9da7a7", -- Court elevation [-10.938, 21.363]
    },
    ["111000"]={
        "6a375bd373965799877684359a1152f0", -- Parked red-hot-hatchback
        "8ce152041e5f5e598b49b38f90b51066", -- Parked white-delivery-van
        "d61c377ead105ec99bccc9e89a6d3e1e", -- Parked gray-station-wagon
        "e95030d69ced51c8887e06ecdf5383ea", -- Parked blue-hatchback-car
        "492c2d646e145cd4a3a1f7ce603abffa", -- Parked white-delivery-van
        "2834d24721105776b3ec8af25b8ae1ff", -- Parked silver-sedan-car
        "7b93ab5a1dbb567f9fa6c3538c09710e", -- Parked blue-hatchback-car
        "34338ab87222567ea97f8e979df5b31f", -- Parked red-hot-hatchback
        "de94e639840b5809ad40c26ce2beb004", -- Parked red-hot-hatchback
        "15159112c435594895ccd61344a5bf20", -- Parked white-delivery-van
        "96ce6b7d8c4e58d88dfde35daddf53ce", -- Parked blue-hatchback-car
        "05eb12ac6ef05493b3b446bcc50dd810", -- Parked silver-sedan-car
        "67fb768759ef5c53a9159e68bb5578ea", -- Parked silver-sedan-car
        "d93fa22f8f27597bb6aa770f0efbf83a", -- Parked gray-station-wagon
        "58295543893f5edda45fdcbf3ec604b3", -- Parked silver-sedan-car
        "b775ebc7c36a52c4a403090a1547fa88", -- Parked gray-station-wagon
        "78a3c0b4ce0a5f5eaf85331b96a2447d", -- Parked silver-sedan-car
        "0031c237d7065f37bc5835d708f41292", -- Parked gray-station-wagon
    },
    ["111110"]={
        "36d652b9a3425f888e169a6f76029e6a", -- Foregate Iron
        "ac59681964f05687a86fb4cc608216d0", -- Foregate Iron L0
        "db4a18ab8d6c51ffb3f1073c1d180a5a", -- Foregate Lead L0
        "f8385370693457edbe767ac480a143b6", -- Foregate Lead L1
        "a5497c3ea03f512ca1b15a5e7634bf75", -- Foregate Linen L1
        "1080890a3c2e5996a81d436c1a16ad74", -- Foregate Linen L2
        "54d31755883554ec809db891f509d6ba", -- Foregate Paint L1
        "a1aa5857144f5ecba27b09cf5194ca98", -- Foregate Paint L2
        "edc5caec516a5c7d902069e1a70504bf", -- Foregate Paving L2
        "c47fa3ab5e6f5a98a468c7bb80f8089e", -- Foregate Timber L1
        "7f23f3e3d83d5ad88cfdf29062f930e6", -- Foregate Timber L2
        "0a5f17230e8a5e87aeffecf643428343", -- Station Brick L0
        "3b3d3a36dca95832b2cccc2862fb1103", -- Foregate Lead L2 / Section 8
        "f3d76e0bf0b4563b954eb41e29048f2c", -- Foregate Paint L3 / Section 3
        "2a7889fc22cf58399302c0e8aef6d619", -- Station Brick L1 / Section 4
    },
    ["101110"]={
        "8e12ee5b7ec3527f9775fac8bb6eb85c", -- Foregate Iron L1
        "38fec70bc716500d8ddec51dbc0fba97", -- Foregate Iron L2
        "b28c08c6cad05684a0c89e7426383a39", -- Foregate Iron L3
        "8792003cf79a593587cab792a0192781", -- Foregate Iron L4
        "b7a91535b33a507da734294e83b7ef1d", -- Foregate Iron L5
        "35210c4420a05d6ab571ee34d05f2d7b", -- Foregate Iron L6
        "98f126517a2253c3bf1d6a07caabf0a3", -- Foregate Lead L5
        "75cb3fa2bce553fe8ace22d0fa682d1a", -- Foregate Lead L6
        "495a8fdf854952cd951674e619985f76", -- Foregate Lead L7
        "3951297b3ad0536b8e6e4e11e3403222", -- Foregate Linen L5
        "bc7794ebe57b5eec919f227a08d6ed8a", -- Foregate Linen L6
        "c5d2703d3c3e5490bffab56acd03f7ce", -- Foregate Linen L7
        "2d90e600520e5444977e9962fc4a6aaf", -- Foregate Paint L6
        "8956a99d96eb54f5a3c718e439f2ae91", -- Foregate Paint L7
        "15f5c7845e02532abe18f4dc1ef6b0de", -- Severn Slate L8
        "e6b2c9f4eda459dab490c033dd23438e", -- Station Brick L5
        "313290f312485de8b73c4e166e569ceb", -- Station Brick L6
        "beb3854fa0905d4d91ceffb06907c808", -- Station Brick L7
        "e9b62c454bae5fc1822547cd1154b175", -- Foregate Lead L1 / Section 6
        "2ad7646609ee5677b538a80bd595923a", -- Foregate Lead L1 / Section 7
        "431eb8687ea15a628a58b7005d56a767", -- Foregate Lead L2 / Section 6
        "e9459953c9f95e2eaed84b1ba077f4b3", -- Foregate Lead L3 / Section 6
        "92de71aee02d508994da8fee228aa81f", -- Foregate Lead L3 / Section 7
        "787b7cc449e858b8aededcce6b8838d8", -- Foregate Lead L4 / Section 6
        "d4081295b8ef5ed29c5b9beab6ff185b", -- Foregate Linen L1 / Section 4
        "0e22ebcebf4a5dd0b4a36d807982d5c7", -- Foregate Linen L1 / Section 5
        "4a6920c73bf25c1689e769a9821e553d", -- Foregate Linen L2 / Section 4
        "293dc78a85335b1c824e05df8e80d031", -- Foregate Linen L2 / Section 5
        "512be916c8895fc1a059c427bf6249fe", -- Foregate Linen L3 / Section 4
        "174c0493cc5a56209757837faa3c26d7", -- Foregate Linen L3 / Section 5
        "d388f906da5852be88f023beb64af0db", -- Foregate Linen L4 / Section 4
        "c914632f252d53b7b5a619a4da860d41", -- Station Brick L1 / Section 2
        "5b6fa5433c485706aaadd55f392358e7", -- Station Brick L2 / Section 3
        "4db906e545ef50cbaba03f06b7156cfb", -- Station Brick L3 / Section 3
        "bae853c7691c5fd9a90d991efb9846c6", -- Station Brick L4 / Section 3
    },
    ["111100"]={
        "eec0c7e1e4e65f048bf4610f23b7ac4d", -- Foregate Lead
        "3626e88e85415418b0f7d59f22cac250", -- Foregate Paint L0
        "28a13018824758a2b2253e6f85d032c0", -- Foregate Paving
        "9660e22caa8850dc852272bd448b92e4", -- Foregate Paving L0
        "d3849d3a8fa35133a479a943dd466bb0", -- Foregate Paving L1
        "2af21625f7e950eb8fd173d6dd597577", -- Foregate Timber L0
        "f3184d295194537b934f60090506e4cc", -- Foregate Iron L0 / Section 2
        "dcebd210533a59b2a74f3ea5c7f08093", -- Foregate Lead L0 / Section 3
        "840e1d87cdec502790b45ddcaba10d9d", -- Foregate Lead L0 / Section 5
        "99576eeab9fd5802b0fffc2a7045f1d2", -- Foregate Lead L0 / Section 7
        "f7615f331d2c5af49e651f997f639836", -- Foregate Lead L0 / Section 9
        "a94bf02a450c5f57bffe3c3120e755c7", -- Foregate Lead L0 / Section 14
        "cadab7d2b44757b2b49d423cb802206a", -- Foregate Lead L0 / Section 15
        "99ac6809df2e582e970fd6431d13e127", -- Station Brick L0 / Section 2
        "49ead1685ccc5ab9955abc513a4b9af9", -- Station Brick L0 / Section 4
    },
    ["101100"]={
        "05e689ba8f8c507cb3b2e7b6bf1424e4", -- Foregate Lead L8
        "c37cf431b74258d38071aa2f044a1067", -- Foregate Leaf L1
        "064eab36c1ad5118bbc9d0eff7b22f9d", -- Foregate Linen L0
        "9b88cae1990a593284da5e15135ff4f8", -- Station Brick L8
        "b6c8892a528152ca90ac41cabc0c4a12", -- Foregate Iron / Section 5
        "091e20b9ac80552e9760ef589664562b", -- Foregate Lead L0 / Section 2
        "740ce7391eea57d79ff962ebb473d6e0", -- Foregate Lead L0 / Section 10
        "7a794623934d5b2da3559dab37bd0053", -- Foregate Lead L0 / Section 12
        "ff371d224c1854f9bf478fbde70958fc", -- Foregate Lead L0 / Section 13
        "55eb0185efc05b3c9ab652dd75b435d9", -- Foregate Lead L1 / Section 2
        "9a3063c88c4b5565991757a8987541ab", -- Foregate Lead L1 / Section 3
        "5d3108a857d359a0a2c4f449784e4b13", -- Foregate Lead L1 / Section 4
        "1f535a0bbc035808b85c051590c8b0fb", -- Foregate Lead L1 / Section 5
        "85faea69a66d58b98633800b8855b6f3", -- Foregate Lead L2 / Section 2
        "7420004566dd560e9450155e8159f440", -- Foregate Lead L2 / Section 3
        "0b99e1153ec150e6b74e0c14785a6a61", -- Foregate Lead L2 / Section 4
        "8a4d1027b6a95f9399a4d3d139b16476", -- Foregate Lead L2 / Section 5
        "99c503369a8852e298c6a767b3534741", -- Foregate Lead L3 / Section 2
        "145ad9a49f0d5a86bd118e14fc4bd872", -- Foregate Lead L3 / Section 3
        "5d28d3bb16d651559520ce00c23a51aa", -- Foregate Lead L3 / Section 4
        "a368b4b0006e517197d7230b68170b49", -- Foregate Lead L3 / Section 5
        "aa67e0fa9656569db37d35c74ef12543", -- Foregate Lead L4 / Section 2
        "2b0d0ef188cf51f4973b681c749407ce", -- Foregate Lead L4 / Section 3
        "082f9880615050778c1f8326358370f0", -- Foregate Lead L4 / Section 4
        "47e9ee1e035650639253055c708a2a8f", -- Foregate Lead L4 / Section 5
        "89a110d9cd9456e684de6fcebc3d0067", -- Foregate Lead L5 / Section 2
        "5f640b75da4654e289cd7ab197f3bb39", -- Foregate Lead L5 / Section 3
        "6a9fd022c2b45bc08eac2110d8db2d93", -- Foregate Lead L5 / Section 4
        "4385c4f2dcc15ee0b85db1edd4d67296", -- Foregate Lead L6 / Section 2
        "f0a5e11d863c5705b19092e77f4613e0", -- Foregate Lead L6 / Section 3
        "97f57990fefd545ba3f3daad695a5d06", -- Foregate Lead L6 / Section 4
        "e65b3a4c26ba51b6ae36adc4bb181f44", -- Foregate Lead L7 / Section 4
        "f13d7fcf19cd5ccf8b4e20c1e2e14fac", -- Foregate Linen L7 / Section 3
        "4417d552fd0a5b7594f4496dd3902409", -- Foregate Paint L7 / Section 2
        "9f86eaf651825a55a743fbc7df4469fc", -- Station Brick L2 / Section 2
        "11ddc1e0914053428238ecb7bec3f0d3", -- Station Brick L3 / Section 2
        "16f207c0ac315638afc7da56c67a95e4", -- Station Brick L4 / Section 2
        "f8da1afdb37d55f9b42f5becd8846a5b", -- Station Brick L5 / Section 2
        "8b08bc65b98e5db2938a10c98b162c25", -- Station Brick L6 / Section 2
        "35befb6b4f0c5ad2a69d724fb5629f6f", -- Station Brick L7 / Section 2
    },
    ["100100"]={
        "2401afd1168251e8b0fd3f47f5003a1b", -- Foregate Leaf L2
        "966353a7a415515ba28017f2588ef025", -- Foregate Leaf L3
        "34d5d97a11a55dbe9d9074e11fdc780c", -- Foregate Leaf L4
        "432cfb571dd358039b53aff6a10d0818", -- Foregate Leaf L5
        "cef5e1a360095fc6bf9d984a159671d4", -- Foregate Linen L1 / Section 2
        "d66e60929ace57edb69580e2cda3be83", -- Foregate Linen L1 / Section 3
        "2e686d9a8165565bb99ad5ffc8ee4b23", -- Foregate Linen L2 / Section 2
        "9549db311f6d5535a0e671b63500cb79", -- Foregate Linen L2 / Section 3
        "089f10532a0a5a7e90b0652d88a60cf6", -- Foregate Linen L3 / Section 2
        "17c4448464645ef2ba68a789368631fc", -- Foregate Linen L3 / Section 3
        "09df6b36d6ab505992924eecbdf448d3", -- Foregate Linen L4 / Section 2
        "67b31ed6105c54219ba85c58df29717c", -- Foregate Linen L4 / Section 3
        "f297fcb089f9585d81853fce243f761f", -- Foregate Linen L5 / Section 2
        "02256126c4fc50349957ee4188e200e3", -- Foregate Linen L5 / Section 3
        "6068cb319e3a5ca6a53259017420efa1", -- Foregate Linen L6 / Section 2
        "985409ee17325e08ab6a3c482e2b9c5a", -- Foregate Linen L6 / Section 3
        "f44a4033cd7d5aedb061925df6c17922", -- Foregate Paint L2 / Section 2
        "9c841b2e03ed574eadf83f7e7d1f6060", -- Foregate Paint L3 / Section 2
        "5cd2ac01bcd95b35be2712743f38f008", -- Foregate Paint L4 / Section 2
        "1016e96b9ac65d3fbfaf9e5b87ebff8c", -- Foregate Paint L5 / Section 2
        "0889face01b65d36900e96292f235608", -- Foregate Paint L6 / Section 2
        "b753698ba6cc5cfe8c2ead16892e9aed", -- Foregate Timber L5 / Section 4
    },
    ["000100"]={
        "201f4717e71e5c60a513d4ffcf315394", -- Foregate Leaf L6
        "9e67553f6b625fad84e6b86512acbdaf", -- Foregate Leaf L7
        "72302142b29b5b98b95b1c5262c80dc2", -- Foregate Lead L7 / Section 5
        "1115191a1c1c548f875fe74820f7c6ee", -- Foregate Linen L7 / Section 4
        "c3cb06ac2f6a5347ab1585cc39c4417a", -- Foregate Timber L1 / Section 2
        "a20b13190ce155bea7ee5b472661ab24", -- Foregate Timber L2 / Section 2
        "0a6258b365955f94bc1568296c66b2d3", -- Foregate Timber L6 / Section 4
    },
    ["101111"]={
        "e42fa29e3be858f980630e3e6a2797ee", -- Foregate Linen L4
        "626e5511d3e353ed9e62f439adefc426", -- Foregate Paint L5
        "0a53e2bf6b5d5511bd9bfc6fe8e9fea7", -- Foregate Timber L4
        "95aca6d9950f508087bda5242de262ce", -- Foregate Lead L2 / Section 7
        "8866ce5d0f015fbe849a1e7ff6d3d8b2", -- Foregate Lead L4 / Section 7
    },
    ["000110"]={
        "f77f5506f2f6598c8979eed793f304e4", -- Foregate Paving L3
        "676ea650fc955372acfd55ca7a76080a", -- Foregate Timber L6
        "83e714dad083513fa02a71081cd92991", -- Foregate Timber L5 / Section 3
    },
    ["100110"]={
        "0234093b375252ab9f7b822078d5cb3e", -- Foregate Timber L5
        "b894dd301e7855c59ec109e5c2aae2bc", -- Foregate Linen L7 / Section 2
        "5c147ed7abc45dceb3f3b6951542f331", -- Foregate Timber L1 / Section 3
        "c5131511651058cc8d5c74222c50de17", -- Foregate Timber L2 / Section 3
        "102982096e24534d9ede5d88df5f5d51", -- Foregate Timber L3 / Section 3
        "d2c189f1c9e954ae9af31a6215e465e7", -- Foregate Timber L4 / Section 3
    },
    ["001100"]={
        "3ba1051dec685263ab9b36ab6c1dcd87", -- Severn Ashlar
        "1cb5772633b558cdab3610e0d67729d2", -- Foregate Lead L6 / Section 8
        "f5118f5e16185e5cb261880cc73d8af4", -- Foregate Linen L6 / Section 6
    },
    ["110100"]={
        "c844caa07fec5f0b877b2b12fe33f83d", -- Foregate Paint L1 / Section 2
    },
}

local function attach()
    local groups={}
    for mask,ids in pairs(sections) do
        local objects={}
        for _,id in ipairs(ids) do
            local object=rm.scene.findByGuid(id)
            if object and object.active then objects[#objects+1]=object end
        end
        groups[mask]=objects
    end
    local phase=0
    return function(seconds)
        if phase>0 and (phase==#times or seconds<times[phase+1]) then return end
        local nextPhase=phase+1
        while nextPhase<#times and seconds>=times[nextPhase+1] do nextPhase=nextPhase+1 end
        for mask,objects in pairs(groups) do
            local show=mask:sub(nextPhase,nextPhase)=="1"
            local shown=phase==0 or mask:sub(phase,phase)=="1"
            if show~=shown then
                for _,object in ipairs(objects) do object.active=show end
            end
        end
        phase=nextPhase
    end
end

return {attach=attach}
